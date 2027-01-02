// A yes or no about a wide place meant for a man (asked by 0x140664EE0; OPEN what is done with it). A place within the penalty area's
// width is always yes. For a wide one: yes while the man is not turned far from the ball or the play is near; else he must already be
// outside the ball on the same side, running on towards the place, and inside the touch line.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

struct WideAsk {   // the caller's record, as PES lays it out
  uint32_t side;
  float bearing;   // degrees
  uint8_t unknown8[0xC];
  float distance_squared_a;  // m2, OPEN of what
  float distance_squared_b;  // m2, OPEN of what
};

// W answers from PES; places are {x, y, z}, m; bearings in degrees.
template <typename W>
bool WideTargetStands(W& w, uint32_t man, const float* target, const WideAsk& ask, const Numbers& n = kNumbers) {
  const uint32_t place = man <= n.last_man ? man % n.side_size : 0;
  w.read_side(ask.side);
  if (w.kind_allows(w.kind(place)) && w.kind_has_lasted(place)) return true;
  if (w.area_half_width() > std::fabs(target[2])) return true;
  if (!w.on_the_way(man, n.wide_margin_a_m)) return true;

  const float way = w.side_way();
  const float* position = w.position(man);
  const float* ball = w.ball();
  const float to_man = w.bearing(ball, position);
  const float across = std::fabs(position[2] - ball[2]);
  float share = 0.0f;
  if (n.share_from_m < across || std::isunordered(n.share_from_m, across))
    share = across < n.share_full_m || std::isunordered(across, n.share_full_m) ? (across - n.share_from_m) * n.share_per_m : 1.0f;
  const float turned = std::fabs(w.turn(way, to_man));
  share *= n.share_degrees;
  if (!(turned <= n.turned_degrees - share || std::isunordered(turned, n.turned_degrees - share)) && across > n.share_from_m) return true;
  if (!(turned <= n.turned_degrees || std::isunordered(turned, n.turned_degrees)) && n.near_b_m2 > ask.distance_squared_b) return true;
  if (n.nearest_b_m2 >= ask.distance_squared_b) return true;
  if (!(turned <= n.little_turned_degrees || std::isunordered(turned, n.little_turned_degrees)) &&
      !(across <= n.share_from_m || std::isunordered(across, n.share_from_m)) &&
      !(n.far_a_m2 < ask.distance_squared_a || std::isunordered(n.far_a_m2, ask.distance_squared_a)) &&
      !w.on_the_way(man, n.wide_margin_b_m)) {
    const float off = std::fabs(w.turn(way, ask.bearing));
    if (!(n.on_bearing_degrees <= off || std::isunordered(n.on_bearing_degrees, off)) &&
        !w.opponent_ahead(man, way, n.ahead_cone_degrees, n.ahead_reach_m))
      return true;
  }

  if (!(std::fabs(position[2]) <= std::fabs(ball[2]) || std::isunordered(std::fabs(position[2]), std::fabs(ball[2]))) &&
      std::fabs(position[2] - ball[2]) > n.outside_ball_m)
    return false;
  if (n.from_target_across_m > std::fabs(position[2] - target[2])) return false;
  const float to_target = w.bearing(position, target);
  if (n.target_turned_degrees > std::fabs(w.turn(way, to_target))) return false;
  const float ball_side = 0.0f <= ball[2] - position[2] || std::isunordered(0.0f, ball[2] - position[2]) ? 1.0f : -1.0f;
  const float target_side = 0.0f > target[2] - position[2] ? -1.0f : 1.0f;
  if (ball_side != target_side) return false;
  const float limit = w.half_width() - n.inside_line_m, out = std::fabs(position[2]);
  return out <= limit || std::isunordered(out, limit);
}

}  // namespace pes::lanes
