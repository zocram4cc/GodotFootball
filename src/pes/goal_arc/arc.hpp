// 0x14211C610: the place on the way from the goal against a point (the ball): its distance out, and its turn towards a post's side.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::goal_arc {

// 0 up to `from`, 1 from `to`, between them in a line.
inline float Rises(float x, float from, float to) {
  if (from >= x) return 0.0f;
  return x >= to ? 1.0f : (x - from) / (to - from);
}

// The shorter way round.
inline float Wrapped(float degrees) {
  if (!(std::fabs(degrees) <= 180.0f)) degrees -= (0.0f > degrees ? -1.0f : 1.0f) * 360.0f;
  return degrees;
}

struct Field {
  float half_length, post_z, line_x, wide_z;  // +0x00, +0x08, +0x18, +0x1C
};

// `off_front`: deg, how far the point's bearing from the goal is from straight out; `most_deg` from where it counts fully.
inline float Radius(const Numbers& n, const Field& field, float side, float point_x, float point_z, float off_front, float most_deg) {
  const float deep = Rises(side * point_x, field.half_length * n.deep_share, field.line_x - n.deep_margin_m);
  const float wide = Rises(std::fabs(point_z), field.post_z, field.wide_z);
  float turned = 0.0f;
  if (!(0.0f >= off_front)) turned = off_front >= most_deg ? 1.0f : off_front / most_deg;
  float radius = turned * n.by_angle_m;
  radius += wide * n.by_width_m;
  radius += field.post_z;
  radius *= deep;
  return radius;
}

// How much of the turn towards the chosen side is taken: all of it in front, none from `none_deg` on.
inline float TurnShare(float off_front, float none_deg) {
  if (0.0f >= off_front) return 1.0f;
  return off_front >= none_deg ? 0.0f : (off_front - none_deg) / (0.0f - none_deg);
}

}  // namespace pes::goal_arc
