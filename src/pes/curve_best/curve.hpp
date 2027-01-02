// The best place between two on the curve table of the man on the ball (IA+0x2B0, written by 0x142138220): where a level, less the curve, is
// highest. No address of PES's is read: the table is handed over.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::curve_best {

struct Entry {
  float place, value, unknown;  // OPEN the third
};
inline constexpr int kEntries = 71;

struct Table {
  Entry entry[kEntries];
  uint8_t unknown_354[0x5C8 - 12 * kEntries];
  float level;                   // +0x5C8
  uint8_t unknown_5cc[0x18];
  float scale;                   // +0x5E4: places to entries, and of the level and values
};
static_assert(sizeof(Table) == 0x5E8);

struct Best {
  float level, zero, place;
};

float ValueAt(const Table& t, float place, const Numbers& n);  // 0x142139650
// `from` is tried first and kept on a tie.
Best BestBetween(const Table& t, float from, float to, const Numbers& n);

}  // namespace pes::curve_best
