// Where a man will be if he keeps his velocity.
#pragma once
#include "../carrier_memory.hpp"

namespace pes::seen_ahead {

using carrier::Vec3;

inline Vec3 PlaceAhead(const Vec3& at, const Vec3& metres_a_tick, float ticks) {
  return {ticks * metres_a_tick.x + at.x, ticks * metres_a_tick.y + at.y, ticks * metres_a_tick.z + at.z};
}

}  // namespace pes::seen_ahead
