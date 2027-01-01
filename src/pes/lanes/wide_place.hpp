// A man out wide near the other goal line, with the ball on his flank: a place for him beside a named man (0x1405969B0, OPEN whom) is
// worked out, on the x of a goal, and if neither the place nor the way to it is held, he is ordered there.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"
#include "pitch_parts.hpp"

namespace pes::lanes {

template <typename W>
bool WidePlace(W& w, uint32_t side, const Numbers& n = kNumbers) {
  const int8_t direction = w.direction();
  const float* position = w.position();
  const Pitch& pitch = w.pitch();
  const float line = pitch.area_x - n.short_of_area_m, along = float(direction) * position[0];
  if (!(line <= along || std::isunordered(line, along))) return false;
  const float az = std::fabs(position[2]);
  if (!(pitch.goal_area_half <= az || std::isunordered(pitch.goal_area_half, az))) return false;
  const float* ball = w.ball();
  if (std::fabs(ball[2]) > pitch.goal_area_half + n.past_half_width_m) return false;
  if (std::fabs(position[2] - ball[2]) > n.man_from_ball_across_m) return false;
  if (w.behind_ball(ball[0], position[0], direction, n.man_behind_ball_m)) return false;
  const float dz = position[2] - ball[2], dx = position[0] - ball[0];
  const float squared = dz * dz + dx * dx;
  if (!(squared <= n.man_from_ball_m2 || std::isunordered(squared, n.man_from_ball_m2))) return false;

  const uint32_t him = w.named_man();
  const float* his = w.position_of(him);
  float apart = n.apart_from_him_m;
  const float between = std::fabs(his[2] - position[2]);
  if (!(n.apart_least_m <= between + apart || std::isunordered(n.apart_least_m, between + apart)))
    apart = n.apart_least_m - between - apart + apart;

  const uint32_t index = side <= 1 ? side == 0 : 0;
  float* place = w.place();
  place[0] = w.goal_x(index);
  place[1] = 0.0f, place[2] = 0.0f;
  const float his_z = his[2], from_man = his_z - position[2];
  place[2] = (0.0f <= from_man || std::isunordered(0.0f, from_man) ? 1.0f : -1.0f) * apart + his_z;
  const float ball_z = ball[2], from_ball = place[2] - ball_z;
  if (!(std::fabs(from_ball) <= n.most_from_ball_across_m || std::isunordered(std::fabs(from_ball), n.most_from_ball_across_m)))
    place[2] = (0.0f > from_ball ? -1.0f : 1.0f) * n.most_from_ball_across_m + ball_z;

  const bool held = w.him_at_place(him, n.round_degrees, n.place_clear_m);
  if (w.near_place(n.place_clear_m) > uint32_t{held}) return false;

  float heading = 0.0f;
  if (!(place[2] == position[2] && place[0] == position[0])) {
    float angle = w.angle_of(place[0] - position[0], place[2] - position[2]);
    if (0.0f > angle) angle += 6.2831854820251465f;
    heading = angle * 57.2957763671875f;
  }
  const float to_x = position[0] - place[0], to_z = position[2] - place[2];
  const float length = std::sqrt(to_z * to_z + to_x * to_x) + n.way_beyond_m;
  const bool held_way = w.him_in_way(him, heading, n.way_cone_degrees, length);
  if (w.in_way(heading, n.way_cone_degrees, length) > uint32_t{held_way}) return false;
  return w.give(n.order_byte_a, n.order_byte_b);
}

}  // namespace pes::lanes
