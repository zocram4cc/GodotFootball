// When PES 2021 takes an opponent to be in the dangerous middle before our goal (0x14052C2A0). Metres, seconds.
#pragma once

namespace pes::dangerous_middle {

struct Numbers {
  float ahead_seconds = 0.1f;  // where he will be
  float up_to = 12;            // minus the box line: so far from the middle towards our goal, and farther
  float inside_box_side = 5;   // m inside the box's side line
  int pad_asked = 3;           // 0x140A55D40 (OPEN)
};
inline constexpr Numbers kPes{};

}  // namespace pes::dangerous_middle
