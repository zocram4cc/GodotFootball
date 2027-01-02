// Every number of "his motion holds him" (PES's 0x140529D30). Values are PES2021.exe's.
#pragma once
#include <cstdint>

namespace pes::held_by_motion {

struct Numbers {
  int always[7] = {17, 20, 44, 45, 80, 82, 87};  // motion kinds that hold him as long as they last (a switch's table)
  float after_contact_s = 0.1f;                  // a strike holds him while its end is further off than this
  float rounding = 0.5f;
};

inline constexpr Numbers kPes{};

}  // namespace pes::held_by_motion
