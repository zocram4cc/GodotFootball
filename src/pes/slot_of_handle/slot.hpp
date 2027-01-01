// Which of a table's 40 slots holds a handle (0x140A3AE50's rules). A handle is a 16-bit id in a low word and a 32-bit generation in the high
// half. No address of PES's here.
#pragma once
#include <cstdint>

namespace pes::slot_of_handle {

inline constexpr int kSlots = 40;
inline constexpr uint32_t kNone = 255;

// With no generation on the asked side any slot without one matches; else id and generation must both be alike.
inline bool Same(uint64_t asked, uint64_t held) {
  const uint32_t generation = uint32_t(asked >> 32);
  if (generation == 0) return uint32_t(held >> 32) == 0;
  return uint16_t(held) == uint16_t(asked) && uint32_t(held >> 32) == generation;
}

}  // namespace pes::slot_of_handle
