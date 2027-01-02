// Questions about ways and places that the run stops (stop_list) ask. Rules only; pes_adapter.cpp answers from PES's match.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::run_ways {

// Could the man who serves (INF: 0x140A63020's) play him where he leads?
template <typename Him>
bool CouldBeServed(Him& he, const Numbers& n) {
  if (n.ranked_squared_least > he.RankedSquaredFromTheGoal()) return false;
  if (!he.FindsTheServer()) return false;
  if (he.IsPastTheBoxLine()) return false;
  if (he.SquaredToTheServer() > n.server_squared_most) return false;
  he.LooksWhereHeLeads();
  if (he.DegreesTheServerIsTurnedFromIt() > n.server_turned_deg) return false;
  return he.IsThatWayAllowed();
}

template <typename Him>
bool MayGoForACross(Him& he, const Numbers& n) {
  if (he.GoalAreaLine() - n.short_of_goal_area_m > he.UpThePitch()) return false;
  if (!he.HasNoWordOfTheCoach()) return false;
  if (he.GoalAreaHalfWidth() - n.inside_goal_area_m > std::fabs(he.Across())) return false;
  if (!he.IsTheBallOnAFlank(n.ball_flank_m)) return false;
  const float him = he.Across(), ball = he.BallAcross();
  if (std::fabs(him) > std::fabs(ball)) return false;  // no wider than the ball
  if ((0 > ball ? -1.f : 1.f) != (0 > him ? -1.f : 1.f)) return false;  // on the ball's side
  if (!he.IsTheBallFarEnoughUp(n.ball_ahead_m)) return false;
  if (n.across_from_ball_m > std::fabs(he.Across() - he.BallAcross())) return false;
  return he.IsAnOpponentInTheSector(n.clear_angle_deg, n.clear_m);
}

// Is the way of the man with the ball open enough to cross? `strictly` widens the three sectors a little.
template <typename Crosser>
bool IsTheCrossersWayOpen(Crosser& he, const Numbers& n, bool strictly) {
  if (!he.IsFound()) return false;
  if (he.NarrowestBallForACross() > std::fabs(he.BallAcross())) return false;
  he.LooksAtHisTeam();
  const float more_m = strictly ? n.wider_m : 0, more_deg = strictly ? n.wider_angle_deg : 0;
  if (he.DegreesHeRunsFromTheAttack() > n.off_the_attack_deg) return false;
  if (he.DegreesHeLooksFromTheAttack() > n.off_the_attack_deg) return false;
  if (he.IsAnOpponentInTheSector(n.far_angle_deg + more_deg, n.far_m + more_m)) return false;
  if (he.IsAnOpponentInTheSector(n.near_angle_deg + more_deg, n.near_m + more_m)) return false;
  return !he.IsAnOpponentInTheSector(n.mid_angle_deg + more_deg, n.mid_m + more_m);
}

// How far from him a place has to be: 10 m, up to 18 with the ball 40 m and more away.
inline float LeastGap(float to_the_ball_m, const Numbers& n) {
  float far = 0;
  if (!(n.ball_near_m >= to_the_ball_m))
    far = to_the_ball_m < n.ball_far_m || std::isnan(to_the_ball_m) ? (to_the_ball_m - n.ball_near_m) / (n.ball_far_m - n.ball_near_m) : 1.f;
  return far * n.gap_more_m + n.gap_m;
}

}  // namespace pes::run_ways
