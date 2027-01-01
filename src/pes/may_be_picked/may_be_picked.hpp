// May this man be picked for a run off the ball? Rules only; pes_adapter.cpp answers from PES's match.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::may_be_picked {

template <typename Him>
bool May(Him& he, const Numbers& n) {
  if (he.IsRuledOutByPes()) return false;
  he.LooksAtTheBall();
  if (!(he.AcrossFromBall() > n.near_across_m) && he.SquaredToBall() > n.far_squared) return false;
  he.LooksAtHisWay();
  const float spot = he.SpotLine();
  if (std::fabs(he.BallZ()) > he.GoalAreaHalfWidth() - n.inside_goal_area_m && std::fabs(he.BallZ() - he.Z()) > n.across_from_ball_m &&
      !he.IsTheBallUpFromHim(n.ball_margin_m) && he.Way() * he.BallX() > spot && n.wide_ball_turn_deg > he.DegreesHisTargetIsOffTheAttack())
    return false;
  if (he.IsTheBallOnAFlank(n.flank_m) && !(he.Way() * he.X() > spot) && !(std::fabs(he.X() - he.BallX()) > n.ahead_of_ball_m) &&
      !he.IsAnOpponentInTheSector(n.sector_deg, n.sector_m) && !(he.DegreesHeRunsOffTheAttack() > n.runs_off_deg)) {
    // running on the way of the attack with nobody ahead: only not yet at full pace
    const float speed = he.Speed();
    if (!(he.AsSpeed(n.fast) > speed)) return false;
  }
  if (he.Word() != n.word_7) return true;
  const float wide = std::fabs(he.BallZ());
  if (!(he.BoxHalfWidth() + n.wide_of_box_m > wide)) return true;
  if (!(wide > he.GoalAreaHalfWidth() - n.inside_for_word_m)) return true;
  const float up = he.Way() * he.BallX();
  if (!(he.BoxLine() + n.past_box_m > up)) return true;
  return !(up > he.BoxLine() - n.short_of_box_m);
}

}  // namespace pes::may_be_picked
