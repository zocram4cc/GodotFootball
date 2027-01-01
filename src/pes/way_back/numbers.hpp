// The numbers of how much a man belongs back (0x1406213B0), read from PES's program. Lengths in metres from PES's zero along the side's way.
#pragma once
#include <cstdint>

namespace pes::way_back {

struct Numbers {
  int32_t match_phase = 5;     // match+0x1554: only in it (OPEN which)
  float deep_full_m = 10.0f;   // this far from the own goal line or nearer: all of it
  float deep_none_m = 20.0f;   // from here on: none
  float behind_full_m = 8.0f;  // behind his own place (team+0x4B4C): all of it from this far
  float score_full = 100.0f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::way_back
