// A short list of eleven entries PES fills and sorts (0x14063E9D0, 0x14063E9F0, 0x14063EA10), and the question of a lane as it is handed on
// (0x14063DE20). Layouts only; PES is asked by pes_adapter.cpp.
#pragma once
#include <cstdint>

#include "../vectors.hpp"

namespace pes::lane_style_lists {

inline constexpr uint32_t kRoom = 11;

// A count and entries of eight bytes, from +4.
struct List {
  uint32_t count;
  uint8_t entry[kRoom][8];
};

inline bool Add(List& l, const void* entry) {
  if (l.count >= kRoom) return false;
  __builtin_memcpy(l.entry[l.count], entry, sizeof(l.entry[0]));
  ++l.count;
  return true;
}

// The lane as 0x14063DC10 takes it: from where, which way, and its three sizes.
struct Lane {
  Vec3 from;
  float bearing, length, angle, width;
};
static_assert(sizeof(Lane) == 28);

}  // namespace pes::lane_style_lists
