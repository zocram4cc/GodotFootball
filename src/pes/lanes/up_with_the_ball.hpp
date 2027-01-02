// Which men of one side are up with the ball: close behind it or ahead of it, or well ahead of a line set by a listed man of the other side.
// The man with the ball is not counted. One bit per place in the side, and a count.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

// W answers from PES: holder(), flag_of_first_side(), direction_of(side) (+1 or -1 along x), listed(direction, side, k) (the k-th man of the
// list PES keeps for that direction), position(man), ball() (m, {x, y, z}), playing(index).
template <typename W>
void UpWithTheBall(W& w, uint8_t& count, uint32_t& places, const Numbers& n = kNumbers) {
  const uint32_t holder = w.holder();
  const bool flag = w.flag_of_first_side();
  const uint32_t side = flag ? 0 : 1, listing = flag ? 1 : 0;
  const int8_t direction = w.direction_of(side);
  float line = 0.0f;
  for (uint32_t k = 0; k < n.side_size; ++k) {
    const uint32_t man = w.listed(direction, listing, k);
    if (man > n.last_man) continue;
    const float* position = w.position(man);
    const float sign = float(direction);
    if (sign * position[0] <= (w.ball()[0] - sign * n.back_man_behind_m) * sign) {
      line = position[0];
      break;
    }
  }
  {
    const float sign = float(direction);
    const float least = w.ball()[0] - sign * n.line_most_behind_m;
    if (!(sign * line > least * sign)) line = least;
  }
  const float sign = float(direction);
  for (uint32_t k = 0, man = side * n.side_size; k < n.side_size; ++k, ++man) {
    if (man > n.last_man || !w.playing(man) || man == holder) continue;
    const float* position = w.position(man);
    const float x = position[0], ball_x = w.ball()[0];
    if (!(x * sign > (ball_x - sign * n.near_ball_behind_m) * sign) && !(x * sign > (sign * n.ahead_of_line_m + line) * sign)) continue;
    if (!(x * sign > (ball_x - sign * n.never_behind_m) * sign)) continue;
    if (std::fabs(position[2] - w.ball()[2]) > n.most_across_m) continue;
    ++count;
    places |= 1u << k;
  }
}

}  // namespace pes::lanes
