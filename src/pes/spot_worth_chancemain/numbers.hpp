// The numbers of 0x14061A400, in PES's own values.
#pragma once

namespace pes::spot_worth {

struct Numbers {
  float near_full_m = 12.0f, near_none_m = 26.0f, near_ramp_m = 14.0f;    // of the distance from a place of 0x140A62780
  float off_full_deg = 25.0f, off_none_deg = 45.0f, off_ramp_deg = 20.0f;  // of the direction from it, off 0x140A4DB20's
  float each = 100.0f;                                                    // points for each of the two
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::spot_worth
