// How much room a man has, by his nearest opponent, as a grade from 0 to 100 (part of 0x14092F5B0).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::room_grade {

inline uint8_t OfDistance(float metres, const Numbers& n) {
  const float share = !(n.none < metres) ? 0.0f : !(metres < n.full) ? 1.0f : (metres - n.none) * n.a_metre;
  return uint8_t(int64_t(share * n.whole));
}

}  // namespace pes::room_grade
