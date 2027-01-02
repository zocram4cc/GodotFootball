// Where PES moves a running man's body: reads what pace.hpp and curve.hpp ask for out of PES's match and writes the results back. Everything here
// knows PES's calling convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-anim-select.md 3 and 4,
// docs/re/pes-re-teamctx.md 4.
#include <algorithm>
#include <bit>
#include <cmath>

#include "../angles.hpp"
#include "../pes_replace.hpp"
#include "../player_skills/on_the_pitch.hpp"
#include "../runner_memory.hpp"
#include "curve.hpp"
#include "pace.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(140A581C0) X(140A58550) X(140A62690) X(140A627E0) X(140A62960) X(140A62D90) X(140479470) \
  X(14046F230) X(140439E50) X(1404BCAD0) X(140591A10) X(141E532D0) X(141E532E0) X(141E5CA20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::running;
using pes::At;
using pes::Call;
using pes::TurnFromTo;
using pes::Wrapped;
using pes::carrier::AddressOf;
using pes::carrier::IsPlayer;
using pes::carrier::Main;
using pes::runner::IsAtEase;
using pes::runner::IsJostling;
using pes::runner::Request;
using pes::runner::Runner;
using pes::runner::RunnerOf;
using pes::runner::RunnerOfBodyInterface;
using pes::runner::RunnerOfSpeedInterface;
using pes::runner::Stance;
using pes::runner::Step;
using pes::runner::Style;
using pes::runner::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kInfoFlags = 0x08, kInfoAbilities = 0x70;
constexpr uint64_t kInfoIsJostling = uint64_t{1} << 27;  // set while his run is one of the jostling styles (0x1406F6CE0)
constexpr int kDefensiveAwareness = 0x15, kSpeed = 0x27, kPhysicalContact = 0x28, kAcceleration = 0x2B;
constexpr int kFullBreath_percent = 100;

constexpr uint64_t kMainMatch = 0x270, kMainPads = 0x180, kMatchTick = 0x1198;
constexpr uint64_t kTeamsAnalysis = 0x18;

// What a man is told to do: of his motion, and what his team has for him next.
constexpr uint64_t kMotionOrder = 0x5D0, kMotionPosition = 0x55C, kMotionMovement = 0x574;  // metres, metres a tick
constexpr int kOrderRunFree = 2, kOrderCover = 0x32;
constexpr uint64_t kTeamReceiver = 0x78, kTeamHasBall = 0x255, kTeamOrders = 0x278, kOrderBytes = 0x40, kTeamAttackRuns = 0xB6E0, kTeamUnknown_B8C4 = 0xB8C4;
constexpr int kAction74 = 74;       // the run up to a dead ball, INF
constexpr uint16_t kMotionSpeedsUpStraightAhead = 0xBDE;
constexpr int kUsainBolt = 115894;  // PES's number for him, a guest of the My Club mode

// Whom he touches.
struct Contact {
  int32_t player;
  uint8_t unknown_04[0x38];
  Vec3 movement;  // of the other against him, metres a tick
  uint8_t unknown_48[0x09], touches;
};
static_assert(offsetof(Contact, movement) == 0x3C && offsetof(Contact, touches) == 0x51);
constexpr uint64_t kMotionContact = 0x610;

float TicksPerSecond(PesState& s) { return Call<float>(s, pes_fn_141E532D0); }

// PES's own order of the sum.
float Kmh(float metres_a_tick, float ticks_per_second) {
  constexpr float kSecondsPerMinute = 60, kMinutesPerHour = 60, kMetresPerKm = 1000;
  return ticks_per_second * kSecondsPerMinute * kMinutesPerHour / kMetresPerKm * metres_a_tick;
}
int Ticks(float frames, float ticks_per_second) {
  constexpr float kFramesPerSecond = 60, kToNearest = 0.5f;
  return int(ticks_per_second * frames / kFramesPerSecond + kToNearest);
}

class Man {
 public:
  Man(PesState& s, Runner he) : s_(s), he_(he) {}

  float Highest() {
    if (!he_.IsPlayer()) return HighestPace(he_.Body(), kPes.officials_speed, kFullBreath_percent);
    return HighestPace(he_.Body(), Ability(kSpeed), Breath());
  }

  float NimblenessBy(int ability) { return he_.IsPlayer() ? Nimbleness(Ability(ability), Breath()) : 0; }

  Legs LegsWith(float highest_pace) {
    const int32_t order = At<int32_t>(Motion(he_.Number()) + kMotionOrder);
    return {.highest_pace = highest_pace, .nimbleness = NimblenessBy(kAcceleration), .brakes_gently = order == kOrderRunFree};
  }

  // One tick of a run: how fast it goes on, and the motion that stands for it.
  void RunsOn(Request& request) {
    const float highest = he_.HighestPace();
    const bool is_running = he_.Does() == Step::kRunLoop;
    if (is_running) NoteTheGait(request, highest);

    float pace = std::clamp(PaceAskedFor(request), 0.0f, highest);
    pace = PaceInATurn(pace, TurnStillToMake(request));
    pace = PaceAmongOpponents(pace, request.facing);
    pace = std::min(pace, highest * ShareOfHighest());
    pace = PaceAfterATick(pace, request.pace, LegsWith(highest), TicksPerSecond(s_));
    if (is_running && Touches()) pace = PaceBehindTouched(pace, WhomHeTouches());

    request.pace = pace;
    if (is_running) he_.Shows(MotionThatStandsFor(request.style, pace));
  }

  void Leans(Request& request) {
    const bool runs_freely = he_.Does() == Step::kRunLoop && !IsJostling(request.style) && request.pace >= kPes.lean.from_pace;
    const bool speeds_up = he_.Motion() == kMotionSpeedsUpStraightAhead;
    const Lean now = {request.lean_legs, request.lean_chest};
    Lean next;
    if (runs_freely || speeds_up) {
      const Bend bend = {request.pace, request.step, request.steps_per_second, request.turn_to_target};
      next = LeanIntoTheCurve(now, speeds_up ? BendWhileSpeedingUp(bend) : bend, OwnersLeanLimits(), Call<int>(s_, pes_fn_141E532E0));
    } else if (he_.Does() != Step::kInit) {
      next = StraightenUp(now, TicksPerSecond(s_));
    }
    request.lean_legs = next.legs, request.lean_chest = next.chest;
  }

 private:
  uint64_t Condition(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A489F0, Main(), player); }
  uint64_t Info(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48910, Main(), player); }
  uint64_t Motion(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Team(int side) { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side); }
  uint8_t AbilityOf(uint32_t player, int which) { return At<uint8_t>(Condition(player) + kInfoAbilities + which); }
  uint8_t Ability(int which) { return AbilityOf(he_.Number(), which); }
  uint8_t Breath() { return Call<uint8_t>(s_, pes_fn_140A581C0, Condition(he_.Number())); }
  uint8_t Energy() { return Call<uint8_t>(s_, pes_fn_140A58550, Condition(he_.Number())); }

  static uint16_t MotionThatStandsFor(Style style, float pace) {
    constexpr uint64_t kMotionsOfStyles = 0x1425DDCF0, kStyleBytes = 0x10, kMotionBytes = 4;
    return At<uint16_t>(kMotionsOfStyles + uint64_t(style) * kStyleBytes + MotionOfPace(pace) * kMotionBytes);
  }

  void NoteTheGait(Request& request, float highest) {
    constexpr float kKmhOfMPerS = 3.6f;
    const Vec3& v = he_.SteadyMovement();
    const float speed_kmh = Kmh(std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z), TicksPerSecond(s_));
    const float pace = SettledPace(request.pace, speed_kmh, highest);
    const int gait = int(GaitOfPace(pace));
    if (gait == request.run.gait) return;
    request.run_before.gait = request.run.gait, request.run_before.speed_kmh = request.run.speed_kmh;
    request.run.gait = gait, request.run.speed_kmh = SpeedOfPace_mPerS(pace, he_.Body()) * kKmhOfMPerS;
  }

  float PaceAskedFor(const Request& request) {
    const Gait gait = Gait(request.gait);
    const bool may_stroll = IsAtEase(request.stance);
    if (request.by_gait || (gait == Gait::kWalk && may_stroll)) return PaceOfGait(gait, may_stroll);
    return PaceOfSpeed(request.speed_kmh, he_.Body(), may_stroll);
  }

  // From standing or stepping he turns while he starts, so what counts is where he already moves.
  float TurnStillToMake(const Request& request) {
    if (he_.Does() != Step::kStepToRun) return request.turn_to_target;
    const Vec3 &now = he_.Position(), &before = he_.PositionBefore();
    const Vec3 movement = {now.x - before.x, now.y - before.y, now.z - before.z};
    float moves;
    Call(s_, pes_fn_14046F230, AddressOf(movement), AddressOf(moves));
    return TurnFromTo(moves, request.way_to_target);
  }

  float PaceAmongOpponents(float pace, float facing) {
    const Style style = he_.RunsIn();
    if (!he_.IsPlayer() || pace <= kPes.shoulder.from_pace || (style != Style::kJostles6 && style != Style::kJostles7)) return pace;
    const uint32_t opponent = NearestOpponent();
    if (!IsPlayer(opponent) || !(At<uint32_t>(Info(opponent) + kInfoFlags) & kInfoIsJostling)) return pace;
    const float his_strength = Ability(kPhysicalContact), opponents_strength = AbilityOf(opponent, kPhysicalContact);
    if (opponents_strength <= his_strength) return pace;

    const Vec3 he = InAMoment(he_.Number()), other = InAMoment(opponent);
    const float x = he.x - other.x, z = he.z - other.z;
    float way;
    Call(s_, pes_fn_140439E50, AddressOf(way), AddressOf(he), AddressOf(other));
    return PaceBesideAStrongerMan(pace, {.distance = std::sqrt(z * z + x * x), .angle = std::abs(TurnFromTo(facing, way)), .his_strength = his_strength, .opponents_strength = opponents_strength});
  }
  uint32_t NearestOpponent() const {
    constexpr uint64_t kNearestTo = 0x22E4C, kEachMan = 200, kEachSide = 0x58;  // each man's list of both sides by distance
    const uint64_t list = he_.Number() < 22 ? he_.Number() * kEachMan : 0;  // from 22 on man 0's, as PES
    return At<uint32_t>(At<uint64_t>(he_.Teams() + kTeamsAnalysis) + kNearestTo + list + (he_.Side() == 0 ? kEachSide : 0));
  }
  Vec3 InAMoment(uint32_t player) {
    const uint64_t motion = Motion(player);
    const Vec3 &at = At<Vec3>(motion + kMotionPosition), &moves = At<Vec3>(motion + kMotionMovement);
    const float ticks = float(uint32_t(Ticks(kPes.shoulder.frames_ahead, TicksPerSecond(s_))));  // PES: as not signed
    return {ticks * moves.x + at.x, ticks * moves.y + at.y, ticks * moves.z + at.z};
  }

  float ShareOfHighest() {
    const Errand errand = HisErrand();
    return he_.IsPlayer() ? ShareHeRunsWith(errand, Ability(kDefensiveAwareness), Energy()) : ShareHeRunsWith(errand, 0, 0);
  }

  // PES gives it to one man by his number.
  bool HasAllOut() {
    if (he_.IsPlayer() && Call<int>(s_, pes_fn_140A62D90, he_.Teams(), he_.Number(), 0) == kUsainBolt) return true;
    return pes::player_skills::HasOnThePitch(s_, he_.Number(), pes::player_skills::Skill::kAllOut);
  }

  Errand HisErrand() {
    const int me = he_.Number(), side = he_.Side();
    const uint64_t team = Team(side);
    if (Call<int>(s_, pes_fn_140A62690, he_.Teams(), side) == me) return Errand::kAllOut;
    if (At<uint8_t>(team + kTeamAttackRuns) || At<uint8_t>(Team(side ^ 1) + kTeamAttackRuns)) return Errand::kAllOut;
    if (HasAllOut()) return Errand::kAllOut;
    if (he_.Action() == kAction74) return Errand::kAllOut;
    if (!he_.IsPlayer()) return Errand::kOfficial;
    if (IsBusy(team)) return Errand::kBusy;
    return At<uint8_t>(team + kTeamHasBall) ? Errand::kAttacks : Errand::kDefends;
  }

  bool IsBusy(uint64_t team) {
    const int me = he_.Number();
    if (Call<int>(s_, pes_fn_140A627E0, he_.Teams(), 0) == me || At<int32_t>(team + kTeamReceiver) == me) return true;
    if (Call<bool>(s_, pes_fn_140479470, At<uint64_t>(Main() + kMainPads), me)) return true;
    if (Call<int>(s_, pes_fn_140A62960, he_.Teams(), he_.Side()) == me) return true;
    if (At<int32_t>(Motion(me) + kMotionOrder) == kOrderCover || At<int32_t>(team + kTeamOrders + he_.Place() * kOrderBytes) == kOrderCover) return true;
    return At<uint8_t>(team + kTeamUnknown_B8C4 + he_.Place());
  }

  const Contact& HisContact() { return At<Contact>(Motion(he_.Number()) + kMotionContact); }
  bool Touches() {
    const Contact& contact = HisContact();
    const Vec3& v = contact.movement;
    return IsPlayer(contact.player) && contact.touches && v.y * v.y + v.x * v.x + v.z * v.z > 0;
  }
  Touched WhomHeTouches() {
    const Contact& contact = HisContact();
    const Vec3 &other = At<Vec3>(Motion(contact.player) + kMotionPosition), &he = he_.Position();
    Vec3 from_him = {other.x - he.x, other.y - he.y, other.z - he.z}, movement = contact.movement;
    Call(s_, pes_fn_1404BCAD0, AddressOf(from_him), -he_.Facing());
    const float back = Wrapped(-Wrapped(he_.Facing()));
    Call(s_, pes_fn_140591A10, AddressOf(movement), AddressOf(back));
    return {.aside = from_him.x, .ahead = from_him.z, .comes_away_kmh = Kmh(movement.z, TicksPerSecond(s_))};
  }

  LeanLimits OwnersLeanLimits() {
    constexpr uint64_t kConstants = 0x1437F4808, kLegs = 0x10, kChest = 0x14, kFullAt = 0x18;
    constexpr int kFreemove = 0x2E;
    const uint64_t freemove = Call<uint64_t>(s_, pes_fn_141E5CA20, At<uint64_t>(kConstants), kFreemove);
    return {.legs = At<float>(freemove + kLegs), .chest = At<float>(freemove + kChest), .full_at_perS = At<float>(freemove + kFullAt)};
  }

  PesState& s_;
  Runner he_;
};

void Answer(PesState& s, float x) { s.xmm[0][0] = std::bit_cast<uint32_t>(x), s.xmm[0][1] = 0; }

// (runner, request)
void RunsOn(PesState& s) { Man(s, RunnerOf(s.gpr[RCX])).RunsOn(At<Request>(s.gpr[RDX])); }

// (runner, request)
void Leans(PesState& s) { Man(s, RunnerOf(s.gpr[RCX])).Leans(At<Request>(s.gpr[RDX])); }

// (runner): once a tick
void NotesHisHighestPace(PesState& s) {
  const Runner he = RunnerOf(s.gpr[RCX]);
  const int32_t tick = At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchTick);
  if (he.HighestPaceOfTick() == tick) return;
  he.HighestPaceOfTick() = tick;
  he.HighestPace() = Man(s, he).Highest();
}

// (runner, wanted pace, pace now)
void PaceAfterATick(PesState& s) {
  const Runner he = RunnerOf(s.gpr[RCX]);
  const float wanted = s.x_f32(1), now = s.x_f32(2);  // before the calls, which use these registers
  Answer(s, pes::running::PaceAfterATick(wanted, now, Man(s, he).LegsWith(he.HighestPace()), TicksPerSecond(s)));
}

// (speed interface, wanted pace, pace now, highest pace)
void SecondsToChange(PesState& s) {
  const Runner he = RunnerOfSpeedInterface(s.gpr[RCX]);  // before the calls, which use these registers
  const float wanted = s.x_f32(1), now = s.x_f32(2), highest = s.x_f32(3);
  Answer(s, pes::running::SecondsToChange(wanted, now, Man(s, he).LegsWith(highest), TicksPerSecond(s)));
}

// (speed interface, by Defensive Awareness)
void Nimbleness(PesState& s) { Answer(s, Man(s, RunnerOfSpeedInterface(s.gpr[RCX])).NimblenessBy(uint8_t(s.gpr[RDX]) ? kDefensiveAwareness : kAcceleration)); }

// (runner, km/h, stance)
void PaceOfSpeed(PesState& s) { Answer(s, pes::running::PaceOfSpeed(s.x_f32(1), RunnerOf(s.gpr[RCX]).Body(), IsAtEase(Stance(int32_t(s.gpr[R8]))))); }

// (speed interface, pace, body)
void SpeedOfPace(PesState& s) { Answer(s, SpeedOfPace_mPerS(s.x_f32(1), s.x_f32(2))); }

// (speed interface, gait, stance)
void PaceOfGait(PesState& s) { Answer(s, pes::running::PaceOfGait(Gait(int32_t(s.gpr[RDX])), IsAtEase(Stance(int32_t(s.gpr[R8]))))); }

// (speed interface, pace)
void GaitOfPace(PesState& s) { s.gpr[RAX] = uint32_t(pes::running::GaitOfPace(s.x_f32(1))); }

// (runner)
void PlayingAStep(PesState& s) { Answer(s, pes::running::PlayingAStep(RunnerOf(s.gpr[RCX]).Body())); }

// (speed interface, nimbleness)
void PlayingATurn(PesState& s) { Answer(s, pes::running::PlayingATurn(RunnerOfSpeedInterface(s.gpr[RCX]).Body(), s.x_f32(1))); }

// (body interface, at ease, pace, turn)
void BendsBy(PesState& s) {
  const Runner he = RunnerOfBodyInterface(s.gpr[RCX]);
  const float turn = s.x_f32(3), pace = s.x_f32(2);  // before the call, which uses these registers
  const bool at_ease = uint8_t(s.gpr[RDX]);
  Answer(s, pes::running::BendsBy(turn, pace, he.HighestPace(), at_ease, TicksPerSecond(s)));
}

}  // namespace

PES_REPLACE(1406CBF70, RunsOn, {s.gpr[RDX], sizeof(Request)}, {s.gpr[RCX] + Runner::kMotion, 2}, {s.gpr[RCX] + Runner::kMotionHasChanged, 1})
PES_REPLACE(1406CBC10, Leans, {s.gpr[RDX] + offsetof(Request, lean_legs), sizeof(Lean)})
PES_REPLACE(1406F99F0, NotesHisHighestPace, {s.gpr[RCX] + Runner::kHighestPaceOfTick, 8})
PES_REPLACE_ANSWERS_A_FLOAT(1406E66D0, PaceAfterATick)
PES_REPLACE_ANSWERS_A_FLOAT(1406EAB00, SecondsToChange)
PES_REPLACE_ANSWERS_A_FLOAT(1406E9F90, Nimbleness)
PES_REPLACE_ANSWERS_A_FLOAT(1406B9E80, PaceOfSpeed)
PES_REPLACE_ANSWERS_A_FLOAT(1406B9AA0, SpeedOfPace)
PES_REPLACE_ANSWERS_A_FLOAT(1406B9E50, PaceOfGait)
PES_REPLACE_ANSWERS(1406BA030, GaitOfPace, sizeof(Gait))
PES_REPLACE_ANSWERS_A_FLOAT(1406BA070, PlayingAStep)
PES_REPLACE_ANSWERS_A_FLOAT(1406E9F10, PlayingATurn)
PES_REPLACE_ANSWERS_A_FLOAT(1406BA180, BendsBy)
