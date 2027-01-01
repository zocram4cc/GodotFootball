// Whether a ball to a point before the goal is one for the man.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::ball_across_goal {

template <typename He>
bool IsOneForHim(He& he, int32_t tick, const Numbers& n = kPes) {
  he.Look();
  const float wide = std::abs(he.PointZ());
  if (!(he.GoalHalfWidth() - n.inside_post_m <= wide)) {  // before the goal
    if (!(float(he.Direction()) * he.PointX() <= he.HalfLength() - n.before_line_m)) return true;
  }
  if (wide > he.GoalHalfWidth()) return false;
  const float direction = float(he.Direction());
  if (he.GoalAreaLine() > direction * he.PointX()) return false;
  const float way = he.BallsWay();
  const float off = std::abs(he.OffHisSidesWay(way));
  const float his_x = he.HisX();
  if (!(off <= n.back_way_deg) && direction * he.PointX() >= direction * his_x) return true;
  const int at = tick > n.last_tick ? n.last_tick : (tick < 0 ? 0 : tick);
  const float speed = he.BallSpeedAt(at);
  const float rate = he.TicksPerSecondAsNumber() * n.seconds_in_an_hour;
  if (n.fast_metres / rate > speed) return false;
  return !(n.least_deg > off) && !(off > n.most_deg);
}

}  // namespace pes::ball_across_goal
