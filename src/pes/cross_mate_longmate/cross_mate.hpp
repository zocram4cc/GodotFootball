// To whom the man on the ball crosses, and which of his men may get a cross. Rules only; pes_adapter.cpp answers the questions from PES's match.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::cross_mate {

inline constexpr uint32_t kNoMate = 0xFF;

// A man may get a cross, when PES's passes say he can be got to, and
//   the ball does not have to go to him within 60 degrees of the way his team attacks (a cross goes across or back),
//   he is at least 10 m from the ball, the pass is not too hard, and the man on the ball is not turned more than 135 degrees from him;
// then a man right at the goal, or close and in front of it, gets it. Another has to be in range and in front of it, with the nearest
// opponent over 10 m from him and nobody of theirs within 15 m of him in the lane to their goal.
template <typename Him>
bool MayGetACross(Him& he, const Numbers& n) {
  if (!he.CanBeGotTo()) return false;
  if (n.goal_side_deg > he.DegreesFromTheWayOfTheAttack()) return false;
  if (n.ball_farther_m * n.ball_farther_m > he.SquaredFromTheBall()) return false;
  if (he.PassDifficulty() > n.pass_difficulty) return false;
  if (he.DegreesFromWhereTheCarrierFaces() > n.turned_deg) return false;
  he.LookAtTheGoal();
  if (he.IsAtTheGoal()) return true;
  if (he.IsCloseToTheGoal() && he.IsInFrontOfTheGoal()) return true;
  if (!he.IsInRangeOfTheGoal() || !he.IsInFrontOfTheGoal()) return false;
  if (!he.IsTheNearestOpponentFartherThan(n.opponent_farther_m * n.opponent_farther_m)) return false;
  return he.IsTheLaneToTheGoalFreeFor(n);
}

// Of those who may, the tallest; of two as tall, the first by number.
template <typename Team>
uint32_t ManForTheCross(Team& team) {
  uint32_t best = kNoMate;
  for (int nth = 0; nth < 11; ++nth) {
    const uint32_t man = team.MateAt(nth);
    if (man >= 22 || team.IsTheCarrier(man) || !team.MayGetACross(man)) continue;
    if (best < 22) {
      const auto so_far = team.Height(best);  // PES asks for the best one's first
      if (!(so_far < team.Height(man))) continue;
    }
    best = man;
  }
  return best;
}

}  // namespace pes::cross_mate
