// The limits PES 2021 puts on a man's values in a line of three (0x140631160). Metres.
#pragma once

namespace pes::line_limits {

struct Numbers {
  int many = 3;                  // above this the team's count at 0x7B21 asks 0x1406405C0 first (OPEN)
  float near_our_box = 3;        // m beyond the box line in our half: fully pulled from here
  float from = 5;                // and not at all nearer the middle than the box line minus this
  float pulls = 0.8f;
  float farthest = 15;           // from his place in the shape
  float nearest_of_end = 8;      // for the first or the last of the line
};
inline constexpr Numbers kPes{};

}  // namespace pes::line_limits
