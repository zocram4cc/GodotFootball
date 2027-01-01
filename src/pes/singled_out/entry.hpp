// Is a man singled out by somebody (0x140A64260)? The layout of the match's table of men it reads. No address of PES's here.
#pragma once
#include <cstddef>
#include <cstdint>

namespace pes::singled_out {

inline constexpr int kEntries = 24, kPicks = 2;

struct Entry {
  uint8_t kind;  // OPEN: 0, 2 and the rest stand for side 0, 1 and 2
  uint8_t unknown_01[5];
  uint8_t off_06;  // OPEN: a pick with it set does not count
  uint8_t unknown_07[6];
  uint8_t flag_0D;  // OPEN
  uint8_t unknown_0E[0x12];
  uint32_t man;
  uint8_t unknown_24[0x50];
};
static_assert(sizeof(Entry) == 0x74 && offsetof(Entry, off_06) == 6 && offsetof(Entry, flag_0D) == 0xD && offsetof(Entry, man) == 0x20);

inline int SideOfKind(uint8_t kind) { return kind == 0 ? 0 : kind == 2 ? 1 : 2; }

// The man's place in the table, kEntries for none.
inline int Find(const Entry* entries, uint32_t man) {
  for (int k = 0; k < kEntries; ++k)
    if (entries[k].man == man) return k;
  return kEntries;
}

}  // namespace pes::singled_out
