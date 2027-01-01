// The numbers of 0x1405976D0 (metres and degrees unless said).
#pragma once

#include <cstdint>

namespace pes::run_target {

struct Numbers {
  float least_ahead = 1.f;                 // the way has to lead this far forward
  float half_turn = 180.f, turn = 360.f;
  int role_kind_2 = 2;                     // OPEN: the side's per-man entry +0x294
  float share_base = 0.699999988079071f, share_more = 0.30000001192092896f;  // of the turn towards the limit
  float short_from = 7.f, long_from = 18.f;  // across to the analysis' spot: full share below, none above
  float far_m = 1000.f;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::run_target
