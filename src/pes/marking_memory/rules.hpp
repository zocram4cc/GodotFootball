// Small readings of what PES keeps for marking (0x140529430, 0x140529CF0). No address of PES's here.
#pragma once
#include <cstddef>
#include <cstdint>

namespace pes::marking_memory {

inline constexpr int kMenOfASide = 11, kPressersInKind5 = 2, kRestartKind5 = 5;

// The team's count of pressers: never below nought, except in restarts of kind 5 (OPEN which), where it is instead never above two.
inline int32_t PressCount(int32_t kept, bool goes_on, int32_t restart_kind) {
  if (!goes_on && restart_kind == kRestartKind5) return kept > kPressersInKind5 ? kPressersInKind5 : kept;
  return kept < 0 ? 0 : kept;
}

// Where in the table of 11 by 11 by 11 bytes; -1 outside it.
inline int TablePlace(uint8_t first, uint8_t second, uint8_t third) {
  if (first >= kMenOfASide || second >= kMenOfASide || third >= kMenOfASide) return -1;
  return (first * kMenOfASide + second) * kMenOfASide + third;
}

}  // namespace pes::marking_memory
