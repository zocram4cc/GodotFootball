// How free a place is of the defenders about it (0x142139080): the sums. No address of PES's here.
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "numbers.hpp"

namespace pes::receiver_freedom {

struct Point {
  float x, y, z;
};
struct Defender {
  uint8_t counts, unknown_01[7];
  uint8_t flagged;  // +0x08 of the entry (INF: the goalkeeper)
  uint8_t unknown_09[3];
  Point at;         // +0x0C
  float reach;      // +0x18
  float bearing;    // +0x1C
};
static_assert(sizeof(Defender) == 32 && offsetof(Defender, at) == 0x0C && offsetof(Defender, bearing) == 0x1C);
struct List {
  Point origin, one, other;  // +0x00, +0x0C, +0x18
  uint8_t unknown_24[8];
  uint32_t count;
  Defender defender[1];      // `count` of them, from +0x30
};
static_assert(offsetof(List, count) == 0x2C && offsetof(List, defender) == 0x30);

// The widest it can be: the angle between the list's two points, seen from the place.
inline float OpennessOfTheAngle(float one_bearing, float other_bearing, const Numbers& n = kPes) {
  float turn = other_bearing - one_bearing;
  if (std::fabs(turn) > 180.0f) turn -= (0.0f > turn ? -1.0f : 1.0f) * 360.0f;
  const float wide = std::fabs(turn);
  if (0.0f >= wide) return 0.0f;
  return wide >= n.wide_enough ? 1.0f : wide / n.wide_enough;
}

inline float DistancePart(float squared, const Numbers& n = kPes) {
  if (!(0.0f < squared)) return 0.0f;
  return squared >= n.distance_part_squared ? 1.0f : (squared - 0.0f) / (n.distance_part_squared - 0.0f);
}

// 1 when the place lies right in the defender's direction, 0 from the edge of his cone on; the cone narrows to `least` with distance.
inline float InHisCone(float off, float distance_part, bool flagged, const Numbers& n = kPes) {
  const float least = flagged ? n.cone_least_flagged : n.cone_least;
  if (!(0.0f < off)) return 1.0f;
  const float limit = (n.cone_full - least) * distance_part + least;
  return off < limit ? (off - limit) / (0.0f - limit) : 0.0f;
}

inline float CappedByDistance(float open, float squared, const Numbers& n = kPes) {
  float share = 0.0f;
  if (!(n.fades_from_squared >= squared))
    share = squared < n.origin_farthest_squared ? (squared - n.fades_from_squared) / n.fades_over : 1.0f;
  const float cap = 1.0f - share;
  return open < cap ? open : cap;
}

}  // namespace pes::receiver_freedom
