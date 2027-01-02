// The numbers of 0x140A55D40.
#pragma once

namespace pes::pad_on_side {

struct Numbers {
  int pads = 24;
  int ask_the_pad = 4;  // a pad's setting of 4 (OPEN what it is) asks the pad's own object for the number
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::pad_on_side
