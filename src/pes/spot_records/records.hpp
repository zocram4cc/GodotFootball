// Small records: a spot on offer, a list of them, and a point on the ground.
#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>

#include "../carrier_memory.hpp"

namespace pes::spot_records {

using carrier::Vec3;

struct Spot {
  int32_t one, other, third;
  Vec3 at;
};
struct Spots {
  uint32_t count;
  Spot spot[1];  // as many as `count`
};
struct Ground {
  float x, z;
};
static_assert(sizeof(Spot) == 24 && offsetof(Spot, at) == 0x0C && offsetof(Spots, spot) == 4);

inline void Swap(Spot& one, Spot& other) { std::swap(one, other); }
inline Ground OnTheGround(const Vec3& point) { return {point.x, point.z}; }
inline Vec3 FromTheGround(const Ground& point) { return {point.x, 0, point.z}; }

}  // namespace pes::spot_records
