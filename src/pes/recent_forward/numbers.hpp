// The numbers of 0x140632320.
#pragma once

namespace pes::recent_forward {

struct Numbers {
  unsigned recent_s = 2;        // how old the record may be
  float forward_deg = 70.0f;    // off 0x140A4F210's direction for the side
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::recent_forward
