// The first way of building a feint (PES 0x14212C2C0), for a man with skill 3. Either the ball is coming to him and was played to him
// by the last two events, or it is at his feet, his back is to the way the plan wants and nobody is near.
#pragma once

#include <cmath>

#include "numbers.hpp"

namespace pes::feint_first_way {

template <class Man>
bool OnAComingBall(Man& he) {
  he.LookAtTheBallsWay();
  if (kNumbers.low_ball > he.BallHeight()) {  // a height that is no number skips this, as PES
    if (std::sqrt(he.SpeedZ() * he.SpeedZ() + he.SpeedX() * he.SpeedX()) * kNumbers.rising_share > he.SpeedY()) return false;
  }
  if (!he.WereTheLastTwoEventsHis()) return false;
  he.AnswerThePlansWay(kNumbers.kind_on_the_ball);
  return true;
}

template <class Man>
bool TurningAway(Man& he) {
  if (he.BallHeight() > kNumbers.low_ball) return false;
  if (he.BodyOffHisMotion() > kNumbers.body_off) return false;
  if (he.BallsWayOffThePlan() > kNumbers.ball_off) return false;
  if (kNumbers.back_to_it > he.BodyOffThePlan()) return false;
  if (he.IsTheWayTaken()) return false;
  if (he.OpponentNear() >= kNumbers.opponent_answer_below) return false;
  he.AnswerTheTurn();
  return true;
}

template <class Man>
bool Build(Man& he) {
  he.LookHimUp();
  if (!he.HasTheSkill()) return false;
  return he.IsTheBallComing() ? OnAComingBall(he) : TurningAway(he);
}

}  // namespace pes::feint_first_way
