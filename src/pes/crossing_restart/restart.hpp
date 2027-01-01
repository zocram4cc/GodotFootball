// Is a restart one to cross from (0x140A532F0's rules)? No address of PES's here. The pitch's x along, z across, metres.
#pragma once
#include <cmath>

namespace pes::crossing_restart {

inline constexpr int kAlways = 4, kWhenWideAndDeep = 5;  // PES's kinds of restart (OPEN their names)

// Both coordinates taken along the side's direction: in the other half's corner by the box, no nearer the middle than the box's side.
inline bool WideAndDeep(float onward, float across, float box_half_width, float box_depth) {
  return !(0.0f > onward) && !(box_half_width > std::fabs(across)) && !(box_depth > onward);
}

}  // namespace pes::crossing_restart
