// The list of eleven men PES's score of a receiver (0x142137F90) starts with, emptied (0x1421376B0). No address of PES's here.
#pragma once
#include <cstddef>
#include <cstdint>

namespace pes::receiver_freedom {

inline constexpr uint32_t kNobody = 0xFF;

struct Listed {
  uint8_t counts, unknown_01[3];
  uint32_t player;
  uint8_t flagged, unknown_09[3];
  float at[3];
  uint8_t unknown_18[8];
};
struct Men {
  uint32_t count;
  Listed man[11];
};
static_assert(sizeof(Listed) == 32 && sizeof(Men) == 0x164 && offsetof(Listed, at) == 0x0C);

// PES leaves the padding bytes as they are.
inline void Empty(Men& list) {
  list.count = 0;
  for (Listed& man : list.man) {
    man.counts = 0;
    man.player = kNobody;
    man.flagged = 0;
    for (float& along : man.at) along = 0;
    for (uint8_t& byte : man.unknown_18) byte = 0;
  }
}

}  // namespace pes::receiver_freedom
