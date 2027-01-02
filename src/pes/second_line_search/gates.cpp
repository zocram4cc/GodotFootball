#include "gates.hpp"

#include <cmath>
#include <cstdlib>

namespace pes::second_line_search {

bool IsRunSetUp(SetUpGate& gate, const GateNumbers& numbers) {
  if (!gate.OurManHasPlayedTheEvent()) return false;
  if (int(std::fabs(float(gate.FramesSinceTheEvent()))) < numbers.set_up_frames) return false;
  if (!gate.ThereIsANamedMan() || gate.NamedMansAction() != numbers.set_up_action) return false;
  const Spot to = gate.PlayedTo(), he = gate.NamedMansPadPlace();
  const float across = to.z - he.z, along = to.x - he.x;
  if (numbers.set_up_aim_m2 > across * across + along * along) return false;
  if (gate.AngleOffHeading_deg(to, he) > numbers.set_up_angle_deg) return false;
  return gate.PastTheirLine(gate.NamedMansPadPlace().x, numbers.set_up_line_slack_m);
}

namespace {

// A man of theirs near the middle who is not past their line less the slack.
bool SomeManHoldsTheMiddle(TheirSide& side, const GateNumbers& numbers) {
  for (int number = 0; number < 11; ++number) {
    if (!side.IsOutfieldOnThePitch(number)) continue;
    const Spot he = side.Place(number);
    if (std::fabs(he.z) > side.PitchLine14()) continue;
    if (!side.Past(side.TheirLine(), he.x, numbers.line_slack_m)) return true;
  }
  return false;
}

bool SomeManHoldsTheBox(TheirSide& side, const GateNumbers& numbers) {
  for (int number = 0; number < 11; ++number) {
    if (!side.IsOutfieldOnThePitch(number)) continue;
    const Spot he = side.Place(number);
    if (std::fabs(he.z) > side.PitchLine1C()) continue;
    const float slack = side.HasNoHold(number) ? numbers.held_slack_m : numbers.line_slack_m;
    if (side.Past(side.TheirLine(), he.x, slack)) continue;
    const int order = side.Order(number);
    if (order != numbers.orders_that_do_not_count[0] && order != numbers.orders_that_do_not_count[1]) return true;
  }
  return false;
}

}  // namespace

bool TheirLineIsNotHeld(TheirSide& side, const GateNumbers& numbers) {
  if (side.Past(side.TeamLine(), side.TheirLine(), numbers.team_line_slack_m)) return true;
  if (!SomeManHoldsTheMiddle(side, numbers)) return true;
  return !SomeManHoldsTheBox(side, numbers);
}

}  // namespace pes::second_line_search
