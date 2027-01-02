// The numbers of 0x1405A9820 (metres and degrees).
#pragma once

namespace pes::wide_man_held {

struct Numbers {
  float short_of_wide = 3.f;  // of field +0x1C
  float opponent_within = 2.f, look_half = 90.f, look_far = 15.f;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::wide_man_held
