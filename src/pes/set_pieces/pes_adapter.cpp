// Where PES chooses who takes a set piece and who stands in the wall. Everything here knows PES's calling convention and addresses; nothing else in
// this directory does. What is known of them: docs/re/pes-re-setpiece-choreography.md, docs/re/pes-re-setpiece-kicker.md.
#include <cstring>

#include "../angles.hpp"
#include "../match_controller.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"
#include "takers.hpp"
#include "wall.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                            \
  X(140439E50) X(14043A0A0) X(1404A53E0) X(1404A8930) X(140A3B000) X(140A3B520) X(140A41CC0) X(140A44070) X(140A489F0) X(140A48A10) \
  X(140A48A30) X(140A59AF0) X(140A59EC0) X(140A60A60) X(140A62690) X(140A6A020) X(140A6A200) X(140A79640) X(140A92C80) X(140A92D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::set_pieces;
using pes::At;
using pes::Call;
using pes::Role;
using pes::restart::Restart;
namespace controller = pes::controller;
using controller::Main;
using controller::MatchRecord;
using controller::StoppageRecord;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// The free kick, as the controller has planned it.
struct FreeKickPlan {
  int32_t second_man;  // 0 nobody stands beside the taker; 1 to 3 somebody does (INF: what for)
  uint8_t unknown_04[2], men_in_wall, unknown_07;
  int32_t wall[kMostInTheWall];
  Spot wall_place;
  uint8_t unknown_30[4];
  float wall_faces;  // degrees
  float distance;    // from the ball to the goal
};
static_assert(offsetof(FreeKickPlan, wall) == 0x08 && offsetof(FreeKickPlan, wall_place) == 0x24 && offsetof(FreeKickPlan, distance) == 0x38);

// The controller, besides what match_controller.hpp has.
constexpr uint64_t kMoreInTheWall = 0x2788;                // INF: the coach's order
constexpr uint64_t kTrainingLineUp = 0x58DC, kTrainingLineUpBytes = 0x81C0;

constexpr uint64_t kMainField = 0x2AA8, kMainShootOut = 0x310;
constexpr uint64_t kMatchTaker = 0x173C;  // and the second man after him

// A team.
constexpr uint64_t kTeamAttacks = 0x254, kTeamPlay = 0xC48, kTeamPlanPlaces = 0x46E4, kTeamStaysUp = 0x4B40, kTeamPlaces = 0x4B4C;
constexpr uint64_t kTeamRoles = 0x4BD4, kTeamRolesNow = 0x4C00, kTeamKeepers = 0x8924, kTeamNamed = 0x8E08 + 0x143C;
constexpr uint64_t kPlayerPosition = 0x55C;  // where he stands
constexpr uint64_t kInfoHeight_INF = 0xA1, kInfoLeftFooted = 0xA4;  // INF; restart/pes_adapter.cpp reads it too

template <typename T>
uint64_t AddressOf(const T& it) { return reinterpret_cast<uint64_t>(&it); }
uint64_t Team(PesState& s, int side) { return Call<uint64_t>(s, pes_fn_140A48A30, Main(), side); }

Pitch ReadPitch() {
  struct Field {
    float half_length, half_width, goal_half_width, unknown_0C[3], penalty_area_line, penalty_area_half_width;
  };
  const Field& field = At<Field>(At<uint64_t>(Main() + kMainField));
  return {.half_length = field.half_length, .goal_half_width = field.goal_half_width,
          .penalty_area_line = field.penalty_area_line, .penalty_area_half_width = field.penalty_area_half_width};
}

bool TakesPart(PesState& s, bool is_training, int player) {
  if (!IsPlayer(player)) return false;
  return is_training ? Call<bool>(s, pes_fn_140A59AF0, controller::Training(), player) : controller::Plays(player);
}

Side ReadSide(PesState& s, uint64_t teams, int number, bool is_training) {
  const uint64_t team = Team(s, number);
  const controller::Squad& squad = controller::SquadOf(s, number);
  Side side;
  for (int place = 0; place < kTeamSize; ++place) {
    const controller::Man& he = squad.At(place);
    const int player = number * kTeamSize + place;
    Man& man = side.man[place];
    man = {.player = player,
           .takes_part = TakesPart(s, is_training, player),
           .may_be_chosen = controller::Plays(player) && Call<bool>(s, pes_fn_140A3B520, AddressOf(he)),
           .role = At<Role>(team + kTeamRoles + place * sizeof(Role)),
           .role_now = At<Role>(team + kTeamRolesNow + place * sizeof(Role)),
           .plan_place = At<Spot>(team + kTeamPlanPlaces + place * sizeof(Spot)),
           .team_place = At<Spot>(team + kTeamPlaces + place * sizeof(Spot)),
           .stands = At<Spot>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), player) + kPlayerPosition),
           .ability = {}};
    std::memcpy(man.ability, he.set_piece, sizeof man.ability);
  }
  side.attacks = At<int8_t>(team + kTeamAttacks);
  for (int task = 0; task < kTasks; ++task) {
    const int place = Call<int32_t>(s, pes_fn_140A3B000, AddressOf(squad), At<int32_t>(team + kTeamNamed + task * sizeof(int32_t)));
    const int named = side.FirstPlayer() + place;
    side.named[task] = TakesPart(s, is_training, named) ? named : kNobody;
  }
  const int goalkeeper = Call<int32_t>(s, pes_fn_140A62690, teams, number);
  side.goalkeeper = TakesPart(s, is_training, goalkeeper) ? goalkeeper : kNobody;
  side.stays_up_front = At<int32_t>(team + kTeamStaysUp);
  return side;
}

// --- Who takes it

struct SetPiece {
  uint64_t controller;
  const StoppageRecord& stoppage;
  const FreeKickPlan& free_kick;
  const int32_t* men_at_kick_off;  // for each side; 1: a second man stands at the ball
  bool is_training;
};

// The training has fewer men; whoever is left then takes it.
int AnybodyInTraining(PesState& s, const SetPiece& at) {
  return Call<int32_t>(s, pes_fn_1404A8930, controller::TeamsOf(at.controller), at.stoppage.side, at.controller + kTrainingLineUp);
}

int NamedOrBestTaker(PesState& s, const SetPiece& at, const Side& side, Task task) {
  const int taker = NamedOrBest(side, task);
  return at.is_training && !TakesPart(s, true, taker) ? AnybodyInTraining(s, at) : taker;
}

int ThrowInTaker(PesState& s, const SetPiece& at, const Side& side) {
  const int thrower = Thrower(side, at.stoppage.spot);
  if (thrower != kNobody) return thrower;
  return at.is_training ? AnybodyInTraining(s, at) : NearestMan(side, at.stoppage.spot);
}

int FreeKickTakerOf(PesState& s, const SetPiece& at, const Side& side, int first) {
  const uint64_t match = MatchRecord();
  const int at_the_ball = At<int32_t>(match + kMatchTaker);
  const bool stands_ready = controller::ClockOf(match).play == controller::Play::kAwaitsKick && TakesPart(s, at.is_training, at_the_ball);
  const int taker = FreeKickTaker(side, at.stoppage.spot, ReadPitch(), stands_ready ? at_the_ball : kNobody, first);
  return taker == kNobody && at.is_training ? AnybodyInTraining(s, at) : taker;
}

// The first goalkeeper of the team's list who plays; `now` if there is none.
int GoalKickTaker(PesState& s, const SetPiece& at, const Side& side, int now) {
  if (at.is_training)
    for (const Man& man : side.man)
      if (man.role_now == Role::kGoalkeeper) return man.player;
  struct Keepers {
    uint32_t count;
    int32_t player[kTeamSize];
  };
  const Keepers& keepers = At<Keepers>(Team(s, at.stoppage.side) + kTeamKeepers);
  for (uint32_t k = 0; k < keepers.count && k < kTeamSize; ++k)
    if (controller::Plays(keepers.player[k])) return keepers.player[k];
  return now;
}

Takers KickOff(PesState& s, const SetPiece& at, Side side, Takers now, Wanted wanted) {
  if (at.is_training)
    for (Man& man : side.man) man.takes_part = man.role != Role::kGoalkeeper && Call<bool>(s, pes_fn_140A59EC0, controller::Training(), man.player, MatchRecord());
  return KickOffTakers(now, wanted, side.man, ReadPitch().half_length, at.men_at_kick_off[at.stoppage.side] == 1, at.is_training);
}

// Whoever was chosen before stays, but for a kick-off.
Wanted WhoIsWanted(PesState& s, const SetPiece& at, Takers now) {
  if (at.stoppage.restart == Restart::kKickOff || !TakesPart(s, at.is_training, now.first)) return {true, true};
  return {false, !TakesPart(s, at.is_training, now.second)};
}

Takers Choose(PesState& s, const SetPiece& at, Takers now) {
  const Wanted wanted = WhoIsWanted(s, at, now);
  if (const uint64_t shoot_out = At<uint64_t>(Main() + kMainShootOut); shoot_out && controller::ClockOf(MatchRecord()).period == controller::Period::kShootOut) {
    if (wanted.first) now.first = Call<int32_t>(s, pes_fn_140A6A200, shoot_out);
    if (wanted.second) now.second = Call<int32_t>(s, pes_fn_140A6A020, shoot_out);  // INF: the goalkeeper
    return now;
  }
  if (controller::IsDrill(s)) {
    const auto drills_man = [&](int which) { return Call<int32_t>(s, pes_fn_140A60A60, Call<uint64_t>(s, pes_fn_140A44070, controller::Drill()), which); };
    if (wanted.first) now.first = drills_man(0);
    if (wanted.second) now.second = drills_man(1);
    return now;
  }
  const Restart restart = at.stoppage.restart;
  if (restart < Restart::kKickOff || restart > Restart::kPeriodEnd) return now;
  const Side side = ReadSide(s, controller::TeamsOf(at.controller), at.stoppage.side, at.is_training);
  switch (restart) {
    case Restart::kKickOff:
    case Restart::kPeriodEnd: return KickOff(s, at, side, now, wanted);
    case Restart::kThrowIn:
      if (wanted.first) now.first = ThrowInTaker(s, at, side);
      break;
    case Restart::kGoalKick: now.first = GoalKickTaker(s, at, side, now.first); break;
    case Restart::kCorner:
      if (wanted.first) now.first = NamedOrBestTaker(s, at, side, CornerOf(side, at.stoppage.spot));
      break;
    case Restart::kFreeKick:
      if (wanted.first) now.first = FreeKickTakerOf(s, at, side, kNobody);
      if (at.free_kick.second_man == 0) break;
      if (at.free_kick.second_man >= 1 && at.free_kick.second_man <= 3 && wanted.second) now.second = FreeKickTakerOf(s, at, side, now.first);
      return now;
    case Restart::kPenalty:
      if (wanted.first) now.first = NamedOrBestTaker(s, at, side, Task::kPenalty);
      break;
    case Restart::kNone: break;
  }
  now.second = kNobody;
  return now;
}

// (controller, both takers, the stoppage, the free kick, the men at a kick-off)
void ChooseTakers(PesState& s) {
  constexpr uint64_t kFifthArgument = 0x28;
  Takers& takers = At<Takers>(s.gpr[RDX]);
  const SetPiece at = {.controller = s.gpr[RCX],
                       .stoppage = At<StoppageRecord>(s.gpr[R8]),
                       .free_kick = At<FreeKickPlan>(s.gpr[R9]),
                       .men_at_kick_off = &At<int32_t>(At<uint64_t>(s.gpr[RSP] + kFifthArgument)),
                       .is_training = controller::IsTraining(s)};
  if (at.stoppage.reason != pes::match_steps::Reason::kForfeit) takers = Choose(s, at, takers);
}

// (the teams, for what, which side, the place that is out of the question)
void WhoIsBest(PesState& s) {
  const Task task = Task(int32_t(s.gpr[RDX]));
  const int not_this_place = int32_t(s.gpr[R9]);
  const Side side = ReadSide(s, s.gpr[RCX], int32_t(s.gpr[R8]), false);
  s.gpr[RAX] = uint32_t(BestFor(task, side.man, not_this_place));
}

// --- The wall

// PES's own tables and sums for angles, 0 along +z and 90 along +x.
float BearingFrom(PesState& s, const Spot& from, const Spot& to) {  // 0 to 360, both included
  constexpr float kFullTurn = 6.2831854820251465f, kDegrees = 57.2957763671875f;
  if (from.z == to.z && from.x == to.x) return 0;
  float bearing = Call<float>(s, pes_fn_140A92D40, to.x - from.x, to.z - from.z);
  if (bearing < 0) bearing += kFullTurn;
  return bearing * kDegrees;
}
float Along(PesState& s, float bearing, float length) { return Call<float>(s, pes_fn_140A92C80, bearing, length); }

// How far to the side of the pitch's axis the goal lies, seen from the ball.
float AngleToTheGoal(PesState& s, const Spot& ball, const Spot& goal) {
  float axis = 0, to_goal = 0;
  Call(s, pes_fn_1404A53E0, AddressOf(axis), AddressOf(goal));
  Call(s, pes_fn_140439E50, AddressOf(to_goal), AddressOf(ball), AddressOf(goal));
  return std::abs(Call<float>(s, pes_fn_14043A0A0, axis, to_goal));
}

void PutTheWall(PesState& s, FreeKickPlan& plan, const Spot& ball, const Spot& goal, float goal_half_width) {
  constexpr float kQuarterTurn = 90, kHalfTurn = 180;
  constexpr WallNumbers n;
  Spot covers = goal;
  if (plan.men_in_wall > 1) covers.z = ball.z < 0 ? (goal_half_width + n.beside_post_m) * -1 : goal_half_width + n.beside_post_m;
  const float back = BearingFrom(s, covers, ball), back_from_goal = BearingFrom(s, goal, ball);
  plan.wall_place = ball;
  plan.wall_place.x -= Along(s, back, n.ball_away_m);
  plan.wall_place.z -= Along(s, back + kQuarterTurn, n.ball_away_m);
  const bool is_turned = ball.z < 0 ? ball.x < 0 : ball.x > 0;
  plan.wall_faces = kQuarterTurn - back_from_goal + (is_turned ? kHalfTurn : 0);
}

// Whoever takes it would bend the ball around the wall with his better foot.
bool ATakerSuitsTheSide(PesState& s, const Spot& ball, float attacks) {
  const bool is_for_the_left_foot = ball.z * attacks < 0;
  for (int k = 0; k < 2; ++k) {
    const int taker = At<int32_t>(MatchRecord() + kMatchTaker + k * sizeof(int32_t));
    if (IsPlayer(taker) && At<uint8_t>(Call<uint64_t>(s, pes_fn_140A489F0, Main(), taker) + kInfoLeftFooted) == is_for_the_left_foot) return true;
  }
  return false;
}

// The tallest first, by PES's own sort: men of the same height may change places in it.
void SortByHeight(PesState& s, std::span<Defender> wall) {
  constexpr uint8_t kNoPlace = 10;
  struct {
    struct {
      int32_t player = kNobody;
      float height = 0;
    } men[2][kTeamSize];
    uint8_t count[2] = {}, place[kPlayers];
  } list;
  std::memset(list.place, kNoPlace, sizeof list.place);
  const int side = wall[0].player >= kTeamSize;
  for (const Defender& man : wall) list.men[side][list.count[side]++] = {man.player, float(man.height)};
  Call(s, pes_fn_140A79640, AddressOf(list), true);
  for (size_t k = 0; k < wall.size(); ++k) wall[k].player = list.men[side][k].player;
}

// (controller, the free kick, the stoppage)
void PlaceWall(PesState& s) {
  constexpr WallNumbers n;
  const uint64_t controller = s.gpr[RCX];
  FreeKickPlan& plan = At<FreeKickPlan>(s.gpr[RDX]);
  const StoppageRecord& stoppage = At<StoppageRecord>(s.gpr[R8]);
  const Spot& ball = stoppage.spot;
  const Pitch pitch = ReadPitch();
  const float attacks = At<int8_t>(Team(s, stoppage.side) + kTeamAttacks);
  const bool is_drill = controller::IsDrill(s), is_training = controller::IsTraining(s);
  const Spot goal = {.x = attacks * pitch.half_length};

  plan.distance = Distance(ball, goal);
  plan.men_in_wall = is_drill ? n.most_men : MenInTheWall(ball, attacks, plan.distance, AngleToTheGoal(s, ball, goal), pitch, At<int32_t>(controller + kMoreInTheWall));
  for (int32_t& player : plan.wall) player = kNobody;
  if (plan.men_in_wall == 0) return;
  PutTheWall(s, plan, ball, goal, pitch.goal_half_width);

  const int defending = stoppage.side == 0;
  const uint64_t team = Team(s, defending);
  Defender men[kTeamSize];
  for (int place = 0; place < kTeamSize; ++place) {
    const int player = defending * kTeamSize + place;
    men[place] = {.player = player,
                  .takes_part = TakesPart(s, is_training, player),
                  .is_goalkeeper = At<Role>(team + kTeamRolesNow + place * sizeof(Role)) == Role::kGoalkeeper,
                  .is_on_the_pitch = controller::Plays(player),
                  .is_needed_elsewhere = Call<bool>(s, pes_fn_140A41CC0, team + kTeamPlay, controller::TeamsOf(controller), player),
                  .height = At<uint8_t>(Call<uint64_t>(s, pes_fn_140A489F0, Main(), player) + kInfoHeight_INF)};
  }
  Defender wall[kMostInTheWall];
  const int chosen = ChooseWall(men, plan.men_in_wall, is_drill || is_training, wall);
  if (chosen > 0 && plan.distance < n.by_height_below_m && std::abs(ball.z) < n.by_height_half_width_m && ATakerSuitsTheSide(s, ball, attacks))
    SortByHeight(s, {wall, size_t(chosen)});
  for (int k = 0; k < chosen; ++k) plan.wall[k] = wall[k].player;
}

}  // namespace

PES_REPLACE(1404A7D60, ChooseTakers, {s.gpr[RDX], sizeof(Takers)}, {s.gpr[RCX] + kTrainingLineUp, kTrainingLineUpBytes})
PES_REPLACE(1404A9CE0, PlaceWall, {s.gpr[RDX], sizeof(FreeKickPlan)})
PES_REPLACE_ANSWERS(140A621F0, WhoIsBest, 4)
