// Who of one side stands in a way: an area that opens from a place towards a direction.
// A man counts where he will be some ticks from now. He is in the way when that place lies in the area, or when his run up to then crosses
// the way's middle line. The nearest of them to the start is named.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

struct Way {          // as PES lays it out
  float start[3];     // m
  float direction;    // degrees
  float length;       // m: of the middle line
  float opening;      // degrees
  float reach;        // m: how far the area goes back behind its start
};

struct Found {
  uint32_t man;
  float distance_squared;  // m2, over the ground, from the way's start
};

struct Men {
  uint32_t nearest;
  uint32_t count;
  Found found[11];
};

// W answers from PES: keep(place) (puts it where PES has it), playing(man), position(man), velocity(man) (m per tick), side_of(man), bearing_from_start(place) (degrees),
// in_the_area(place), run_crosses_middle(from, to).
template <typename W>
void MenInTheWay(W& w, Men& men, const Way& way, uint32_t side, uint32_t left_out, bool keeper_too, uint32_t ticks, const Numbers& n = kNumbers) {
  men.nearest = n.nobody;
  men.count = 0;
  const uint32_t keeper = w.keeper();
  float least = -1.0f;
  for (uint32_t k = 0, man = side * n.side_size; k < n.side_size; ++k, ++man) {
    if (man > n.last_man || man == left_out || !w.playing(man)) continue;
    if (!keeper_too && man == keeper) continue;
    const float* position = w.position(man);
    const float* velocity = w.velocity(man);
    const float t = float(ticks);
    const float along_x = t * velocity[0], along_y = t * velocity[1], along_z = t * velocity[2];
    float there[3] = {along_x + position[0], along_y + position[1], along_z + position[2]};
    w.keep(there);
    if (w.side_of(left_out) != side) {  // the other side: only those not behind the way
      float limit = way.opening * n.cone_share + n.cone_margin_degrees;
      limit = limit > n.cone_least_degrees ? limit : n.cone_least_degrees;
      float off = w.bearing_from_start(there) - way.direction;
      if (std::fabs(off) > n.turned_back_degrees) off -= (0.0f > off ? -1.0f : 1.0f) * n.full_circle_degrees;
      if (std::fabs(off) > limit) continue;
    }
    if (!w.in_the_area(there) && !w.run_crosses_middle(position, there)) continue;
    const float dz = there[2] - way.start[2], dx = there[0] - way.start[0];
    const float squared = dz * dz + dx * dx;
    if (men.count < n.list_size) men.found[men.count] = {man, squared}, ++men.count;
    if (men.nearest == n.nobody || least > squared) men.nearest = man, least = squared;
  }
}

}  // namespace pes::lanes
