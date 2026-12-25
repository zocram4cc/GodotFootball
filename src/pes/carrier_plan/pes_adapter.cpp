// Where PES asks for the plan of the man on the ball: reads what plan.hpp asks for out of PES's match. Everything here knows PES's calling convention
// and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-carrier-ai.md 4.4, docs/re/pes-re-com-styles.md.
#include <cmath>

#include "../angles.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../translated/pes_dispatch.hpp"
#include "plan.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                   \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A489D0) X(140A3AF90) X(140474C40) X(14069A3E0) X(140698950) X(14063C560) X(140A3E190) X(14063C950) \
  X(140A60300) X(140A6CBD0) X(140A57650) X(14042D470) X(140A57450) X(14046F230) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier_plan;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2 };

struct Vec3 {
  float x = 0, y = 0, z = 0;
};

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainBall = 0x40, kMainMatch = 0x270, kMainField = 0x2AA8;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldHalfWidth = 0x04, kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;
constexpr uint64_t kTeamAttackRuns = 0xB6E0, kTeamFlag = 0xB8A2, kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0;
constexpr uint64_t kInfoGifts = 0x70, kManListedGifts = 0x30 + 0x08;  // the same block twice: abilities a byte each, then what he has
constexpr uint64_t kGiftSkills = 0x40, kGiftStyles = 0x48, kGiftComStyles = 0x4C;
constexpr uint64_t kMotionPosition = 0x55C;
constexpr uint32_t kPlayers = 22;
constexpr uint32_t kOfTheCarrier = 255;  // whose pressure is asked for

// The parts of PES's thinking man, as it hands them to every plan.
struct Himself {
  int32_t player, unknown_04, side, number, unknown_10;
  float forward;
  Vec3 position;
  float up_the_pitch;
  uint8_t unknown_28[0x14];
  int32_t role;
  uint8_t unknown_40[0x08];
  int32_t foot, instruction_dribble, unknown_50, instruction_pass;
};
static_assert(offsetof(Himself, up_the_pitch) == 0x24 && offsetof(Himself, role) == 0x3C && offsetof(Himself, instruction_pass) == 0x54);
struct Senses {
  uint8_t unknown_00[0x18];
  float moment;
  uint8_t unknown_1C[0x1C];
  float facing, unknown_3C;
  Vec3 ball;
  uint8_t unknown_4C[0x20], has_the_ball, unknown_6D[2], shot_is_blocked, unknown_70, may_cross_early;  // INF, the last three
};
static_assert(offsetof(Senses, facing) == 0x38 && offsetof(Senses, ball) == 0x40 && offsetof(Senses, has_the_ball) == 0x6C && offsetof(Senses, may_cross_early) == 0x71);
struct TeamPlan {  // INF
  int32_t unknown_00, mode, unknown_08[2], crosser, unknown_14, long_passer, unknown_1C[4];
  uint32_t clock_a, clock_b;
};
static_assert(offsetof(TeamPlan, clock_a) == 0x2C);
struct Thought {
  uint64_t teams;
  const Himself* he;
  const Senses* senses;
  uint64_t view, attack;
  const TeamPlan* team;
};

struct Zone {  // where something may happen: a box on the pitch if its shape is 0
  int32_t shape;
  float x, z, length, width;
};
constexpr uint64_t kViewPassZone = 0x1D0, kViewCrossZones[] = {0x278, 0x294}, kViewGoal = 0x9CC, kViewPressure = 0x2124;
constexpr uint64_t kGoalAnySector = 0x16C, kGoalDistance = 0x170, kGoalAngle = 0x174, kGoalSector = 0x178, kGoalDepth = 0x17C;

const Thought& ThoughtAt(uint64_t address) { return At<Thought>(address); }
uint64_t AddressOf(const auto& v) { return reinterpret_cast<uint64_t>(&v); }
uint64_t Main() { return At<uint64_t>(kMatchMain); }
float FieldAt(uint64_t what) { return At<float>(At<uint64_t>(Main() + kMainField) + what); }
uint64_t TeamOf(PesState& s, const Thought& t) { return Call<uint64_t>(s, pes_fn_140A48A30, Main(), t.he->side); }
int Attack(const Thought& t) { return At<int32_t>(t.attack + 0x08); }
bool IsPlayer(uint32_t number) { return number < kPlayers; }
void Answer(PesState& s, bool answer) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | answer; }

Gifts GiftsAt(uint64_t block) {
  return {.skills = At<uint64_t>(block + kGiftSkills), .styles = At<uint32_t>(block + kGiftStyles), .com_styles = At<uint32_t>(block + kGiftComStyles)};
}

Carrier CarrierOf(PesState& s, const Thought& t) {
  constexpr uint64_t kFinishing = 0x1A, kDribbling = 0x17, kLoftedPass = 0x1C, kSpeed = 0x27, kPhysicalContact = 0x28, kKickingPower = 0x2A;
  const uint64_t block = Call<uint64_t>(s, pes_fn_140A489F0, Main(), t.he->player) + kInfoGifts;
  const uint64_t squad = Call<uint64_t>(s, pes_fn_140A489D0, Main(), t.he->player >= 11);
  const auto ability = [&](uint64_t which) { return At<uint8_t>(block + which); };
  return {.now = GiftsAt(block),
          .listed = GiftsAt(Call<uint64_t>(s, pes_fn_140A3AF90, squad, t.he->player) + kManListedGifts),
          .can = {.dribbling = ability(kDribbling), .finishing = ability(kFinishing), .lofted_pass = ability(kLoftedPass), .speed = ability(kSpeed),
                  .physical_contact = ability(kPhysicalContact), .kicking_power = ability(kKickingPower)},
          .instruction_dribble = t.he->instruction_dribble,
          .instruction_pass = t.he->instruction_pass,
          .role = t.he->role};
}

GoalView GoalOf(const Thought& t) {
  const uint64_t goal = t.view + kViewGoal;
  return {.distance = At<float>(goal + kGoalDistance), .angle = At<float>(goal + kGoalAngle), .sector = At<int32_t>(goal + kGoalSector),
          .depth = At<int32_t>(goal + kGoalDepth), .any_sector = (At<uint8_t>(goal + kGoalAnySector) & 1) != 0};
}

float Bearing(PesState& s, const Vec3& from, const Vec3& to) {
  float bearing;
  Call(s, pes_fn_140474C40, AddressOf(from), AddressOf(bearing), AddressOf(to));
  return bearing;
}
Vec3 GoalHeAttacks(const Thought& t) { return {int(t.he->forward) == 1 ? FieldAt(kFieldHalfLength) : -FieldAt(kFieldHalfLength), 0, 0}; }

Situation SituationOf(PesState& s, const Thought& t) {
  return {.goal = GoalOf(t),
          .up_the_pitch = t.he->up_the_pitch,
          .box_line = FieldAt(kFieldBoxLine),
          .turned_away = pes::AngleBetween(Bearing(s, t.he->position, GoalHeAttacks(t)), t.senses->facing),
          .attack = Attack(t),
          .team_flag = At<uint8_t>(TeamOf(s, t) + kTeamFlag) != 0};
}

bool IsOnTheRight(float z, float forward) { return (z >= 0) == (forward >= 0); }  // INF: left or right, seen by himself

// --- When each plan may start: (the plan, his thought) -> yes or no

void StartBreakthrough(PesState& s) {
  const Thought& t = ThoughtAt(s.gpr[RDX]);
  Answer(s, MayBreakThrough(SituationOf(s, t)) && BreakthroughChance(CarrierOf(s, t)) >= Draw(t.senses->moment, kPes.breakthrough.seed));
}

void StartMiddleShot(PesState& s) {
  const Thought& t = ThoughtAt(s.gpr[RDX]);
  const Situation at = SituationOf(s, t);
  Answer(s, MayLookForTheShot(at, t.senses->shot_is_blocked != 0) && MiddleShotChance(CarrierOf(s, t), at) >= Draw(t.senses->moment, kPes.middle_shot.seed));
}

void StartCurveShot(PesState& s) {
  const Thought& t = ThoughtAt(s.gpr[RDX]);
  constexpr int kFootOne = 1;  // INF: which foot he shoots with
  const float forward = t.he->foot == kFootOne ? t.he->forward : -t.he->forward;
  const Carrier he = CarrierOf(s, t);
  Answer(s, MayCurveIt(SituationOf(s, t), IsOnTheRight(t.he->position.z, forward)) && CurveShotChance(he) >= Draw(t.senses->moment, kPes.curve_shot.seed) &&
                HasTheCurl(he));
}

struct PlanWithAMate {
  uint64_t table;
  uint32_t mate, passed_to;  // Long, SideChange and BehindTheLine keep him at +0x08, PassThrough at +0x0C
};

bool IsInside(PesState& s, uint64_t zone, const Vec3& ball) { return Call<bool>(s, pes_fn_140698950, zone, AddressOf(ball)); }

void StartPassThrough(PesState& s) {
  const auto& plan = At<PlanWithAMate>(s.gpr[RCX]);
  const Thought& t = ThoughtAt(s.gpr[RDX]);
  Answer(s, IsPlayer(plan.passed_to) && MayPassThrough(SituationOf(s, t)) && !IsInside(s, t.view + kViewPassZone, t.senses->ball));
}

uint64_t CrossZone(const Thought& t) { return t.view + kViewCrossZones[IsOnTheRight(t.senses->ball.z, -t.he->forward) ? 0 : 1]; }

void StartCross(PesState& s) {
  const Thought& t = ThoughtAt(s.gpr[RDX]);
  const auto frames = [&](float seconds) {
    constexpr float kRounding = 0.5f;
    return uint32_t(int64_t(Call<float>(s, pes_fn_141E532D0) * seconds + kRounding));
  };
  if (!IsInside(s, CrossZone(t), t.senses->ball)) return Answer(s, false);
  if (t.team->crosser == t.he->player) return Answer(s, true);
  const Carrier he = CarrierOf(s, t);
  const Situation at = SituationOf(s, t);
  if (!at.team_flag && CrossChance(he) < Draw(t.senses->moment, kPes.cross.seed)) return Answer(s, false);
  const float beside = std::abs(At<Vec3>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), t.he->player) + kMotionPosition).z);
  Answer(s, !TooEarlyToCross(he, at, {.attack_runs = At<uint8_t>(TeamOf(s, t) + kTeamAttackRuns) != 0,
                                      .wide_of_the_box = beside >= FieldAt(kFieldBoxHalfWidth),
                                      .clocks = {t.team->clock_b, t.team->clock_a},
                                      .limits = {frames(kPes.cross.early_within_s[0]), frames(kPes.cross.early_within_s[1])},
                                      .may_all_the_same = t.senses->may_cross_early != 0}));
}

int Pressed(PesState& s, const Thought& t) { return At<int32_t>(Call<uint64_t>(s, pes_fn_14069A3E0, t.view + kViewPressure, kOfTheCarrier) + 0x10); }

// No long ball: the attack is already up front, the ball is past the middle of his side, nobody presses him, or he has no mate for it.
bool NoLongBall(PesState& s, const PlanWithAMate& plan, const Thought& t) {
  constexpr uint64_t kAnalysisMiddles = 0x3C, kAnalysisLineBytes = 0x14;
  if (Attack(t) == 3 || Attack(t) == 4) return true;
  const float middle = At<float>(At<uint64_t>(t.teams + kTeamsAnalysis) + kAnalysisMiddles + t.he->side * kAnalysisLineBytes);
  if (t.he->forward * t.senses->ball.x > t.he->forward * middle) return true;
  return Pressed(s, t) <= 0 || !IsPlayer(plan.mate);
}

void StartLong(PesState& s) {
  const auto& plan = At<PlanWithAMate>(s.gpr[RCX]);
  const Thought& t = ThoughtAt(s.gpr[RDX]);
  constexpr int kModeLongBalls = 3;  // INF
  if (NoLongBall(s, plan, t)) return Answer(s, false);
  if (t.team->mode == kModeLongBalls || t.team->long_passer == t.he->player || At<uint8_t>(TeamOf(s, t) + kTeamFlag)) return Answer(s, true);
  Answer(s, LongChance(CarrierOf(s, t), Pressed(s, t)) >= Draw(t.senses->moment, kPes.long_ball.seed));
}
void EndLong(PesState& s) { Answer(s, NoLongBall(s, At<PlanWithAMate>(s.gpr[RCX]), ThoughtAt(s.gpr[RDX]))); }

// The mate stands on the side where the ball is not.
bool IsMateAcross(PesState& s, const Thought& t, uint32_t mate) {
  constexpr uint64_t kSnapshotBytes = 0x80, kSnapshotZ = 0x20;
  alignas(16) uint8_t snapshot[kSnapshotBytes];
  Call(s, pes_fn_14063C560, AddressOf(snapshot), t.teams, mate);
  return (At<float>(AddressOf(snapshot) + kSnapshotZ) >= 0) != (t.senses->ball.z >= 0);
}
bool IsTooFarUp(const Thought& t) { return t.he->up_the_pitch > FieldAt(kFieldBoxLine) - kPes.side_change.before_the_box; }
bool IsBallWide(const Thought& t) { return std::abs(t.senses->ball.z) > FieldAt(kFieldHalfWidth) / kPes.side_change.wide_part; }

void StartSideChange(PesState& s) {
  const auto& plan = At<PlanWithAMate>(s.gpr[RCX]);
  const Thought& t = ThoughtAt(s.gpr[RDX]);
  Answer(s, IsPlayer(plan.mate) && !IsTooFarUp(t) && (!IsBallWide(t) || IsMateAcross(s, t, plan.mate)));
}

// One touch at the goal: a mate's pass comes to him in front of it. PES asks this to start the plan, and it is over as soon as it no longer holds.
void CanShootFirstTime(PesState& s) {
  constexpr uint32_t kLastPass = 3, kEvent16 = 16;
  constexpr uint64_t kEventPlayer = 0x04, kEventSpot = 0x50;
  const Thought& t = ThoughtAt(s.gpr[RDX]);
  const auto& n = kPes.shot_pass;
  if (t.senses->has_the_ball) return Answer(s, false);
  const uint64_t pass = Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(t.teams + kTeamsBallEvents), 0);
  const uint32_t kind = At<uint32_t>(pass);
  if ((kind < 1 || kind > kLastPass) && kind != kEvent16) return Answer(s, false);
  uint64_t himself;
  Call(s, pes_fn_14063C950, AddressOf(*t.he), AddressOf(himself));
  if (At<int32_t>(pass + kEventPlayer) != t.he->side || Call<bool>(s, pes_fn_140A60300, pass + kEventPlayer, AddressOf(himself))) return Answer(s, false);
  const GoalView view = GoalOf(t);
  if (view.InFront() ? !(view.InRange() && view.distance > n.farther_than)
                     : !(view.Close() && view.distance < n.nearer_than && std::abs(view.angle) < n.within_angle))
    return Answer(s, false);

  const Vec3 goal = GoalHeAttacks(t);
  Vec3 passed_from;
  Call(s, pes_fn_140A6CBD0, pass + kEventSpot, AddressOf(passed_from));
  const float x = passed_from.x - goal.x, z = passed_from.z - goal.z;
  if (z * z + x * x > n.passer_within * n.passer_within) return Answer(s, false);
  const Vec3& ball = t.senses->ball;
  const float to_goal = Bearing(s, ball, goal);
  if (pes::AngleBetween(to_goal, t.senses->facing) > n.turned_from_goal || pes::AngleBetween(to_goal, Bearing(s, ball, passed_from)) > n.pass_against_goal)
    return Answer(s, false);
  const uint64_t real_ball = At<uint64_t>(Main() + kMainBall);
  if (n.slowest_ball_kmh > Call<float>(s, pes_fn_14042D470, Call<float>(s, pes_fn_140A57650, real_ball, 0))) return Answer(s, false);
  Vec3 way;
  float rolls_to;
  Call(s, pes_fn_14046F230, Call<uint64_t>(s, pes_fn_140A57450, real_ball, AddressOf(way), 0), AddressOf(rolls_to));
  const Vec3& he = At<Vec3>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), t.he->player) + kMotionPosition);
  Answer(s, pes::AngleBetween(Bearing(s, passed_from, he), rolls_to) <= n.pass_off_him);
}

// --- When it is over

void EndUpFront(PesState& s) { Answer(s, Attack(ThoughtAt(s.gpr[RDX])) < kPes.breakthrough.from_attack); }  // Breakthrough and CurveShot

void EndMiddleShot(PesState& s) {
  const Thought& t = ThoughtAt(s.gpr[RDX]);
  Answer(s, GoalOf(t).Close() || t.senses->shot_is_blocked);
}

void EndPassThrough(PesState& s) {
  const auto& plan = At<PlanWithAMate>(s.gpr[RCX]);
  Answer(s, !IsPlayer(plan.passed_to) || !MayPassThrough(SituationOf(s, ThoughtAt(s.gpr[RDX]))));
}

void EndCross(PesState& s) {
  constexpr uint64_t kNoZone = 0x1425CF054;  // what PES takes for a zone that is no box
  const Thought& t = ThoughtAt(s.gpr[RDX]);
  const Zone& drawn = At<Zone>(CrossZone(t));
  const Zone& zone = drawn.shape == 0 ? drawn : At<Zone>(kNoZone);
  const float length = zone.length + kPes.cross.wider_when_kept, width = std::abs(FieldAt(kFieldHalfWidth) - FieldAt(kFieldBoxHalfWidth));
  // Longer towards his own goal, and as wide as the wing.
  const float x = zone.x - std::abs(length - zone.length) * t.he->forward * 0.5f;
  const float z = (zone.z >= 0 ? 1.0f : -1.0f) * std::abs(width - zone.width) * 0.5f + zone.z;
  const Vec3& ball = t.senses->ball;
  const bool inside = ball.x > x - length * 0.5f && length * 0.5f + x > ball.x && ball.z > z - width * 0.5f && width * 0.5f + z > ball.z;
  Answer(s, !inside || t.senses->shot_is_blocked);
}

void EndSideChange(PesState& s) {
  const auto& plan = At<PlanWithAMate>(s.gpr[RCX]);
  const Thought& t = ThoughtAt(s.gpr[RDX]);
  Answer(s, !IsPlayer(plan.mate) || IsTooFarUp(t) || (IsBallWide(t) && !IsMateAcross(s, t, plan.mate)));
}

// --- The choice, every time he thinks

struct Plans {
  struct Each {
    uint64_t table, memory;
  } each[kPlans];
  int32_t chosen;
  uint8_t unknown_A4[0x28];
  int32_t aims_at;  // INF: what the chosen plan answers for the next step
};
static_assert(offsetof(Plans, chosen) == 0xA0 && offsetof(Plans, aims_at) == 0xCC);
enum Question { kForget = 0, kUpdate = 1, kMayStart = 2, kIsOver = 3, kStart = 4, kGoOn = 5, kAim = 7 };

uint64_t Ask(PesState& s, const Plans::Each& plan, Question question, uint64_t thought) {
  return Call<uint64_t>(s, pes_dispatch_lookup(At<uint64_t>(plan.table + question * sizeof(uint64_t))).fn, AddressOf(plan), thought);
}

// (his plans, his thought)
void Choose(PesState& s) {
  constexpr uint64_t kMatchPlay = 0x116C, kMatchStopped = 0x11D4;
  constexpr int kStopped = 2;
  Plans& plans = At<Plans>(s.gpr[RCX]);
  const uint64_t thought = s.gpr[RDX], match = At<uint64_t>(Main() + kMainMatch);
  const auto is = [](uint64_t answer) { return uint8_t(answer) != 0; };
  if (At<int32_t>(match + kMatchPlay) == kStopped && At<int32_t>(match + kMatchStopped) != 0) {
    if (plans.chosen != kNone) Ask(s, plans.each[plans.chosen], kForget, plans.chosen);
    plans.chosen = kNone;
    return;
  }
  Ask(s, plans.each[kNone], kUpdate, thought);
  for (const int plan : kPes.order) Ask(s, plans.each[plan], kUpdate, thought);
  if (plans.chosen != kNone && is(Ask(s, plans.each[plans.chosen], kIsOver, thought))) {
    const int over = plans.chosen;
    plans.chosen = kNone;
    Ask(s, plans.each[over], kForget, thought);
  }
  if (plans.chosen == kNone) {
    for (const int plan : kPes.order) {
      if (!is(Ask(s, plans.each[plan], kMayStart, thought))) continue;
      plans.chosen = plan;
      Ask(s, plans.each[plan], kStart, thought);
      break;
    }
  }
  Ask(s, plans.each[plans.chosen], kGoOn, thought);
  plans.aims_at = int32_t(Ask(s, plans.each[plans.chosen], kAim, thought));
}

}  // namespace

PES_REPLACE(14211E2D0, Choose, {s.gpr[RCX], sizeof(Plans)})
PES_REPLACE_ANSWERS(14211A800, StartBreakthrough, 1)
PES_REPLACE_ANSWERS(14211B460, StartMiddleShot, 1)
PES_REPLACE_ANSWERS(14211AF20, StartCurveShot, 1)
PES_REPLACE_ANSWERS(14211B7B0, StartPassThrough, 1)
PES_REPLACE_ANSWERS(14211AB10, StartCross, 1)
PES_REPLACE_ANSWERS(14211B1D0, StartLong, 1)
PES_REPLACE_ANSWERS(14211B870, StartSideChange, 1)
PES_REPLACE_ANSWERS(14211A030, CanShootFirstTime, 1)
PES_REPLACE_ANSWERS(14211A550, EndUpFront, 1)
PES_REPLACE_ANSWERS(14211A630, EndMiddleShot, 1)
PES_REPLACE_ANSWERS(14211A670, EndPassThrough, 1)
PES_REPLACE_ANSWERS(14211A340, EndCross, 1)
PES_REPLACE_ANSWERS(14211A570, EndLong, 1)
PES_REPLACE_ANSWERS(14211A700, EndSideChange, 1)
