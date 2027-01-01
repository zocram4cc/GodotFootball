// Between PES's match and list.hpp: the order of his thoughts (0x1421111B0) and when one is old enough (0x142110AC0).
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../carrier_choice/thoughts.hpp"
#include "../better_play.hpp"
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "list.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A627E0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::carrier_list;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kManHimself = 0x1C, kManSenses = 0x78, kManGoesOn = 0xE7, kManAttack = 0x32B0, kManThoughts = 0x3E20, kManDribble = 0x4204;
constexpr uint64_t kThoughtAnswer = 0x0C, kAnswerFrame = 0x1C;  // the frame it was thought in
constexpr uint64_t kFieldHalfLength = 0x00, kFieldHalfWidth = 0x04, kFieldBoxLine = 0x18;
constexpr uint64_t kTeamPlaceKinds = 0x4C00, kAttackStage = 0x08, kTeamPlanMode = 0x04;
constexpr int kGoalkeeper = 0, kWantsLongBalls = 3, kNoWayOn = 3;  // INF, the last two

bool IsPlayedByAHuman(const Senses& senses) { return At<int32_t>(AddressOf(senses)) == 1; }

Moment MomentOf(PesState& s, uint64_t man, const Thought& t) {
  const Himself& he = *t.he;
  const Senses& senses = *t.senses;
  const Plans& plans = *t.plans;
  const Goal& goal = GoalOf(t.view);
  const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), he.side);
  const int number = IsPlayer(he.player) ? he.player % kTeamSize : 0;
  const uint32_t has_the_ball = Call<uint32_t>(s, pes_fn_140A627E0, t.teams, 0);
  constexpr int kOutWide = 3;
  return {.played_by_a_human = IsPlayedByAHuman(At<Senses>(man + kManSenses)),
          .another_has_the_ball = IsPlayer(has_the_ball) && has_the_ball != uint32_t(he.player),
          .is_goalkeeper = At<int32_t>(team + kTeamPlaceKinds + 4 * number) == kGoalkeeper,
          .plan = plans.chosen,
          .in_front = goal.IsInFront(),
          .in_range = goal.IsInRange(),
          .close = goal.IsClose(),
          .out_wide = goal.sector == kOutWide,
          .holds_a_target = plans.holds_target != 0,
          .through_ball_is_found = uint8_t(plans.each[pes::carrier_plan::kPassThrough].memory) != 0,
          .goes_on = At<uint8_t>(man + kManGoesOn) != 0,
          .before_the_box = senses.ball.x * he.forward < FieldAt(kFieldBoxLine) - kPes.cut_back_until,
          .attack = At<int32_t>(man + kManAttack + kAttackStage),
          .plays_long = At<int32_t>(t.team_plan + kTeamPlanMode) == kWantsLongBalls && senses.has_the_ball,
          .needs_a_way_out = plans.may_cross_or_play_safe || plans.unknown_C4 == kNoWayOn,
          .forward_before_one_two = pes::better_play::Has(pes::better_play::kForwardBeforeOneTwo) && senses.ball.x * he.forward >= 0,
          .safe_pass_as_a_last_resort = pes::better_play::Has(pes::better_play::kPassesBeforeTheTackle) && senses.ball.x * he.forward >= 0 &&
                                        plans.chosen == pes::carrier_plan::kNone && PressureOnTheCarrier(t.view).within[0] > 0,
          .shorter_if_not_long = pes::better_play::Has(pes::better_play::kLongOnlyToAFreeMan) && senses.ball.x * he.forward < 0};
}

// (the man, his thought)
void PutInOrder(PesState& s) {
  const uint64_t man = s.gpr[RCX];
  const List list = OrderOf(MomentOf(s, man, At<Thought>(s.gpr[RDX])));
  auto& thoughts = At<pes::carrier_choice::Thoughts>(man + kManThoughts);
  thoughts.count = uint32_t(list.count);
  std::memset(thoughts.place, -1, sizeof thoughts.place);
  for (int nth = 0; nth < list.count; ++nth) {
    thoughts.kind[nth] = list.kind[nth];
    thoughts.place[list.kind[nth]] = int8_t(nth);
  }
}

// (the man, the kind, the thought) -> may he act on it
void IsOldEnough(PesState& s) {
  const uint64_t man = s.gpr[RCX], thought = s.gpr[R8];
  const int kind = int(s.gpr[RDX]);
  if (!thought) {
    s.gpr[RAX] = 0;
    return;
  }
  const Himself& he = At<Himself>(man + kManHimself);
  const Senses& senses = At<Senses>(man + kManSenses);
  constexpr uint64_t kFrame = 0x04, kFramesWithBall = 0x14;
  const uint64_t answer = thought + kThoughtAnswer, now = AddressOf(senses);
  const int act = At<int32_t>(answer);
  const float x = std::abs(senses.ball.x), z = std::abs(senses.ball.z);
  constexpr int kALevel = 100;
  s.gpr[RAX] = MayActOnIt({.kind = kind,
                           .act = Act(act),
                           .frames_old = At<int32_t>(now + kFrame) - At<int32_t>(answer + kAnswerFrame),
                           .frames_with_ball = At<int32_t>(now + kFramesWithBall),
                           .team_level = he.level / kALevel,
                           .played_by_a_human = At<int32_t>(now) != 0,
                           .has_a_dribble = At<int32_t>(man + kManDribble) != 0,
                           .near_a_line = x >= FieldAt(kFieldHalfLength) - kPes.near_the_line || z >= FieldAt(kFieldHalfWidth) - kPes.near_the_line},
                          Call<int>(s, pes_fn_141E532E0));
}

}  // namespace

PES_REPLACE(1421111B0, PutInOrder, {s.gpr[RCX] + kManThoughts, offsetof(pes::carrier_choice::Thoughts, answer)})
PES_REPLACE_ANSWERS(142110AC0, IsOldEnough, 1)
