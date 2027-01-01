// The record of a man's view of the goal: 0x140698CC0 makes it, 0x140699610 clears it, 0x1406996C0, 0x1406996F0 and 0x1406997E0 ask it.
#pragma once
#include <cstddef>
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::goal_view {

inline constexpr int kSlots = 13;
struct Slot {
  uint8_t bytes[0x1C];  // set up by 0x140698320 and cleared by 0x140698910
};
struct View {
  Slot slots[kSlots];   // what each holds is OPEN
  uint32_t flags;       // bit 0, and bits 11 and 12 (OPEN)
  float age;            // below 0: nothing seen
  uint32_t unknown_174;
  int32_t first, second;  // 3 when cleared (OPEN)
  float unknown_180[8];   // 11, 12, 18, 24, 16, 22, 15, 40
};
static_assert(offsetof(View, flags) == 0x16C && offsetof(View, age) == 0x170 && offsetof(View, second) == 0x17C && sizeof(View) == 0x1A0);

inline bool Seen(const View& v) { return v.age >= 0.0f; }
inline bool HasHighFlags(const View& v) { return Seen(v) && (v.flags & 0x1800) != 0; }  // 0x1406996C0
inline bool HasFirstFlag(const View& v) { return Seen(v) && (v.flags & 1) != 0; }       // 0x1406996F0
inline bool IsOpen(const View& v) {                                                     // 0x1406997E0
  return Seen(v) && ((v.flags & 1) != 0 || (v.second < 3 && v.first < 3));
}

void Clear(PesState& s, View& view);
void Make(PesState& s, View& view);

}  // namespace pes::goal_view
