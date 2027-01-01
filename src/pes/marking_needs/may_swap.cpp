#include "may_swap.hpp"

#include <cmath>

namespace pes::marking_needs {

namespace {

bool Take(SwapQuestions& q) {
  q.Taken();
  return true;
}

// The place test of a swap towards goal: true if the new one stands so that the man goes over to him without asking further.
bool TowardsGoal(SwapQuestions& q, const Numbers& n) {
  const Body old = q.Old(), him = q.New();
  const float half_width = q.BoxHalfWidth(), way = q.Forward();
  if (!(half_width - n.touchline_margin_m > std::fabs(him.z))) return false;
  const float his_on = way * him.x;
  if (!(n.box_margin_m - q.BoxLine() > his_on)) return false;
  const float ball = q.BallAcross();
  if (q.PlaceHeldBack() && !(std::fabs(old.z) > half_width - n.touchline_margin_m)) {
    if (!(old.x * way + n.nearly_level_m > him.x * way)) return false;
    if (!(std::fabs(ball - old.z) > std::fabs(ball - him.z))) return false;
  }
  const float cur_on = way * q.CurrentXNow();
  if (cur_on - n.nearly_level_m > his_on) return true;
  if (std::fabs(q.CurrentZNow()) > half_width && cur_on + n.wide_level_m > his_on) return true;
  if (!(std::fabs(ball - old.z) > std::fabs(ball - him.z) + n.nearly_level_m)) return false;
  if (!(q.MiddleHalfWidth() + n.middle_extra_m > std::fabs(him.z)) && q.LineOfMan() == 0) return false;
  return cur_on + n.wide_level_m > his_on;
}

}  // namespace

bool MaySwap(SwapQuestions& q, const Numbers& n, uint32_t cur, uint32_t him) {
  if (q.PlanKeepsHim()) return false;
  if (q.HeldElsewhere()) return false;
  const bool asked = q.Asks13();
  const bool eager = uint8_t(q.Level()) >= 3 || asked;
  const float bonus = q.MarkedHimBefore() ? n.marked_him_before_bonus : 0.0f;

  if (!q.Threat(him)) {
    // A new one who is no threat is taken at once only if the one he has is none either and the team or his place asks for him.
    const bool stays = q.JustTakenOffThisMan() || q.Threat(cur) || (!q.Asks14(him) && !q.TeamNames(him)) || q.PlaceHeldBack() ||
                       q.Says52E310(him, cur) || q.Says52DD90(him, cur);
    if (!stays) return Take(q);
    if (q.BehindTheLine(n.line_margin_m) && !eager) return false;
  } else if (q.NoMarkerBefore() && q.TeamSettingEarly(n.early_seconds)) {
    return Take(q);
  } else if (!q.Says52E310(him, cur)) {
    if (q.Says52C2A0(him) || !q.Says622490(cur)) return Take(q);
  }

  q.BeforeTheTurns();
  if (!q.Asks14(cur)) {
    float to_cur, to_him;
    q.TurnsTo(to_cur, to_him);
    const float margin = q.Threat(him) ? n.turn_margin_threat : n.turn_margin;
    if (to_cur + bonus > margin + to_him && TowardsGoal(q, n)) {
      if (!q.Says52C2A0(cur)) return Take(q);
    }
    if (q.Says52DD90(cur, him) && !q.Says52C2A0(cur)) {
      if (!q.Threat(cur) || !q.Says622490(him)) return Take(q);
    }
  }
  if (q.Says52E310(cur, him) && !q.Says52C2A0(cur)) return Take(q);
  const uint32_t other = q.OtherForCurrent();
  if (other <= 21 && q.IsMarkerBefore(other) && q.MayTakeFrom(other) && !q.Says52C2A0(cur)) return Take(q);
  return false;
}

}  // namespace pes::marking_needs
