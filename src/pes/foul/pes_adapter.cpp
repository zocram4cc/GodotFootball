// Where PES's judge weighs a contact: reads what foul.hpp asks for out of PES's match. Everything here knows PES's calling convention and addresses;
// nothing else in this directory does. What is known of them: docs/re/pes-re-duels-fouls.md 2.
#include <cmath>

#include "../angles.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "foul.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A48910) X(140A48A10) X(140A48A30) X(140A489F0) X(140A6C8F0) X(141E532D0) X(140439EF0) X(140458740) X(1405B7390) X(1405B6870)          \
  X(140A72E70) X(140A3E190) X(140A60530) X(140A62EE0) X(140A57800)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::foul;
using pes::AngleBetween;
using pes::At;
using pes::Call;
using pes::Wrapped;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainBall = 0x40, kMainField = 0x2AA8;
constexpr uint64_t kJudgeTeams = 0x3B8, kTeamsBallEvents = 0xE0, kTeamAttacks = 0x254;  // -1 or 1: towards which end
constexpr uint64_t kBallHeading = 0x2944;
constexpr uint64_t kInfoMeant = 0x134, kInfoApproach = 0x12A0, kInfoGoesFor = 0x1478;  // INF: +0x134 he means the foul
constexpr float kNoApproach = -1;
constexpr uint64_t kMotionHeading = 0x554, kMotionPosition = 0x55C;
constexpr float kSlowest_mPerS = 0.6944444179534912f;  // PES's motion never reports less: 2.5 km/h
constexpr float kKmhPerMps = 3.6f;
constexpr uint64_t kFieldBox = 1 << 11;  // of 0x140A72E70's answer: in the box this side attacks
constexpr uint32_t kEventsOfAPlayer[] = {6, 7};  // PES's kinds of ball events; INF: he touched it
constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize;

// PES's packer has put an exchange of this byte into the angle's function. Nothing is known to read it; it stays as it was.
constexpr uint64_t kPackersByte = 0x14494F328, kPackersValue = 0x15B8C6059;

uint64_t Main() { return At<uint64_t>(kMatchMain); }
int SideOf(int player) { return player >= kTeamSize && player < kPlayers; }

struct Body {
  uint64_t at;
  Body(PesState& s, int player) : at(Call<uint64_t>(s, pes_fn_140A48910, Main(), player)) {}
  enum Actions { kKicks = 8, kKicksEnd = 10, kSlide = 11, kSlideOn = 12, kTackle = 13, kBlock = 14, kStagger = 16, kFall = 17, kSave56 = 56, kSave61 = 61, kJostle = 72 };
  int Action() const { return At<int8_t>(at + 1); }
  bool Marked(int bit) const { return At<uint64_t>(at + 8) >> bit & 1; }
  bool IsTackle() const { return Action() == kTackle || Marked(16); }
  Tackle TackleKind() const {
    switch (At<uint8_t>(at + 0x44)) {
      case 2: return Tackle::kLunge;
      case 3: return Tackle::kShoulder;
      default: return Tackle::kOther;
    }
  }
  bool IsReckless() const {
    constexpr uint8_t kKick7 = 7;
    const int a = Action();
    if (a >= kKicks && a <= kKicksEnd) return At<uint8_t>(at + 0x3C) == kKick7;
    return a == kSlide || a == kSlideOn || a == kSave56 || a == kSave61 || (a == kBlock && Marked(7));
  }
  Danger HowDangerous() const {
    if (IsReckless()) return Danger::kReckless;
    if (Action() == kTackle && Marked(6)) return Danger::kHard;
    if (!IsTackle()) return Danger::kNone;
    return TackleKind() == Tackle::kOther ? Danger::kTackle : Danger::kLight;
  }
  Victim AsVictim() const {
    if (Action() == kFall) return Victim::kFalls;
    return Action() == kStagger && Marked(30) ? Victim::kStaggers : Victim::kStandsUp;
  }
  float TackleHeading() const { return At<float>(at + 0x124); }
  uint64_t ContactPoint() const { return at + 0x64; }
};

uint64_t Motion(PesState& s, int player) { return Call<uint64_t>(s, pes_fn_140A48A10, Main(), player); }
uint64_t Info(PesState& s, int player) { return Call<uint64_t>(s, pes_fn_140A489F0, Main(), player); }
float TicksPerSecond(PesState& s) { return Call<float>(s, pes_fn_141E532D0); }
float RunsTo(PesState& s, uint64_t motion) { return Wrapped(Call<float>(s, pes_fn_140458740, motion, kSlowest_mPerS / TicksPerSecond(s))); }
uint64_t Teams(uint64_t judge) { return At<uint64_t>(At<uint64_t>(judge + kJudgeTeams)); }

// All: (judge, ..., the victim, the man who challenged him)
void Angle(PesState& s) {
  const int victim = int32_t(s.gpr[RDX]), other = int32_t(s.gpr[R8]);
  const Body his(s, other), victims(s, victim);
  Approach approach = {.tackle = his.TackleKind(), .is_tackle = his.IsTackle(), .jostles_hard = his.Marked(34), .victim = victims.AsVictim()};
  if (const uint64_t info = Info(s, other); At<float>(info + kInfoApproach) != kNoApproach && At<int32_t>(info + kInfoGoesFor) == victim)
    approach.from_behind = At<float>(info + kInfoApproach);
  SlideWay slide;
  switch (his.Action()) {
    case Body::kSlide: case Body::kSlideOn: {
      approach.challenge = Challenge::kSlide;
      const uint64_t motion = Motion(s, other), victims_motion = Motion(s, victim);
      const float to_him = Wrapped(Call<float>(s, pes_fn_140439EF0, motion + kMotionPosition, victims_motion + kMotionPosition));
      const float heading = RunsTo(s, motion);
      slide = {.off_the_victim = AngleBetween(heading, to_him), .off_his_run = AngleBetween(heading, RunsTo(s, victims_motion))};
      At<uint8_t>(kPackersByte) = At<uint8_t>(kPackersValue);
      break;
    }
    case Body::kJostle: approach.challenge = Challenge::kJostle; break;
    case Body::kTackle: approach.challenge = Challenge::kStandingTackle; break;
  }
  s.gpr[RAX] = AnglePoints(approach, slide);
}

void Speed(PesState& s) {
  const int victim = int32_t(s.gpr[RDX]), other = int32_t(s.gpr[R8]);
  struct { float x, y, z; } a, b;  // metres a tick
  Call(s, pes_fn_140A6C8F0, Motion(s, victim), reinterpret_cast<uint64_t>(&a));
  Call(s, pes_fn_140A6C8F0, Motion(s, other), reinterpret_cast<uint64_t>(&b));
  const float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
  const float closing_kmh = TicksPerSecond(s) * (std::sqrt(y * y + x * x + z * z) * kKmhPerMps);
  s.gpr[RAX] = SpeedPoints(closing_kmh, Body(s, victim).Action() == Body::kFall, Body(s, other).Action() == Body::kJostle);
}

bool PlayedItLast(PesState& s, uint64_t teams, int player) {
  const uint64_t event = Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + kTeamsBallEvents), 0);
  if (At<uint32_t>(event) != kEventsOfAPlayer[0] && At<uint32_t>(event) != kEventsOfAPlayer[1]) return false;
  return Call<bool>(s, pes_fn_140A60530, event + 4) &&
         Call<int32_t>(s, pes_fn_140A62EE0, teams, At<uint32_t>(event + 4), At<uint32_t>(event + 8)) == player;
}

void ActionOf(PesState& s) {
  const uint64_t teams = Teams(s.gpr[RCX]);
  const int victim = int32_t(s.gpr[RDX]), other = int32_t(s.gpr[R8]);
  const Body his(s, other), victims(s, victim);
  Action action = {.danger = his.HowDangerous(), .tackle = his.TackleKind(), .is_tackle = his.IsTackle(), .victim = victims.AsVictim()};
  const bool falls = action.victim == Victim::kFalls;
  action.stops_a_chance = falls && (At<uint8_t>(Info(s, other) + kInfoMeant) || action.danger == Danger::kReckless) &&
                          Call<bool>(s, pes_fn_1405B7390, teams, victim, other);
  uint8_t points = ActionPoints(action);
  if (action.danger == Danger::kLight) {
    const uint64_t ball = At<uint64_t>(Main() + kMainBall);
    const bool he_falls_too = his.Action() == Body::kStagger || his.Action() == Body::kFall;
    if (!he_falls_too && PlayedItLast(s, teams, victim))
      points += MissedBallPoints(AngleBetween(his.TackleHeading(), At<float>(ball + kBallHeading)),
                                 AngleBetween(his.TackleHeading(), At<float>(Motion(s, victim) + kMotionHeading)), falls);
    if (action.tackle == Tackle::kShoulder) {
      const uint64_t at = Call<uint64_t>(s, pes_fn_140A57800, ball), contact = his.ContactPoint();
      const float x = At<float>(contact) - At<float>(at), z = At<float>(contact + 8) - At<float>(at + 8);
      points = WithFarBall(points, std::sqrt(z * z + x * x));
    }
  }
  s.gpr[RAX] = points;
}

// (judge, points, victim, other)
void LevelFor(PesState& s) {
  const uint64_t teams = Teams(s.gpr[RCX]);
  const uint8_t points = uint8_t(s.gpr[RDX]);
  const int victim = int32_t(s.gpr[R8]), other = int32_t(s.gpr[R9]);
  const int8_t attacks = At<int8_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), SideOf(victim)) + kTeamAttacks);
  float spot[3];
  Call(s, pes_fn_1405B6870, reinterpret_cast<uint64_t>(spot), teams, victim, other);
  const uint32_t where = Call<uint32_t>(s, pes_fn_140A72E70, At<uint64_t>(Main() + kMainField), spot[0], spot[2], reinterpret_cast<uint64_t>(&attacks));
  s.gpr[RAX] = LevelOf(points, where & kFieldBox);
}

}  // namespace

PES_REPLACE_ANSWERS(1405B6970, Angle, 1, {kPackersByte, 1})
PES_REPLACE_ANSWERS(1405B7200, Speed, 1)
PES_REPLACE_ANSWERS(1405B6D40, ActionOf, 1)
PES_REPLACE_ANSWERS(1405B6800, LevelFor, 4)
