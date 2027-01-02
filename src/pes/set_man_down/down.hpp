// A man's motion is set down anew: at a place given, or where he was reckoned; one who is off the pitch in a row beside it.
#pragma once
#include <cstdint>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::set_man_down {

// The place of the `nth` man of the 22 while he is off the pitch.
inline carrier::Vec3 PlaceOffThePitch(int32_t man, const Numbers& n = kPes) {
  const int nth = uint32_t(man) <= 21 ? man % 11 : 0;
  return {float(nth) * n.apart_m + n.first_x, 0, (uint32_t(man - 11) <= 10 ? 1.0f : 0.0f) * n.apart_m + n.row_z};
}

// A negative heading never comes here. One that is not a number is kept as it is, bit for bit.
inline float OnceAround(float degrees) { return degrees >= 360 ? degrees - 360 : degrees; }

}  // namespace pes::set_man_down
