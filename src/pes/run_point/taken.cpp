#include "taken.hpp"

#include <cmath>

namespace pes::run_point {

namespace {

// PES's test reads "not more than": a heading that is no number passes it.
bool TurnedLittle(Questions& q, const Numbers& n) {
  const float turned = q.TurnedFrom();
  return turned <= n.turned_degrees || std::isnan(turned);
}

}  // namespace

bool Taken(Questions& q, const Numbers& n) {
  const bool zoned = q.Zoned();
  const float near = zoned ? n.near_zoned_m2 : n.near_m2;
  bool look_level = near > q.DistanceSquared();
  if (!look_level) {
    if (q.Asks62180() != 1 && zoned)
      look_level = true;
    else
      look_level = q.Asks5A4830() || (!zoned && !TurnedLittle(q, n));
  }
  // A man nearly level with the point takes it.
  if (look_level && n.level_m > std::fabs(q.HisZ() - q.PointZ())) return true;

  const float ball = q.BallZ(), wide = std::fabs(ball);
  if (q.BoxHalfWidth() - n.ball_inside_m > wide) return true;
  const float mine = q.HisZ(), across = ball - mine;
  if (std::fabs(across) > n.ball_across_m) return true;
  const float point = q.PointZ();
  const float to_point = 0.0f <= point - mine ? 1.0f : -1.0f, to_ball = 0.0f > across ? -1.0f : 1.0f;
  if (to_point == to_ball) return true;
  if (std::fabs(point) > wide) return true;
  if (n.ahead_degrees > q.OffThePoint()) return true;
  if (q.TurnedBack() > n.turned_degrees) return true;
  if (!q.PastTheBall(n.past_line_m)) return true;
  if (n.past_line_m > std::fabs(q.PlaceZ() - point)) return true;
  return n.most_m2 > q.DistanceSquared();
}

}  // namespace pes::run_point
