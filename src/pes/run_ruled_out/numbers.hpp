// The numbers of 0x14066DAD0 (metres and degrees unless said).
#pragma once

#include <cstdint>

namespace pes::run_ruled_out {

struct Numbers {
  int situation_972 = 972, mark_2 = 2;                // OPEN: 140A62D90's answer, and the mate's entry at +0x8828
  float wide_beyond_box = 1.f, widest = 18.f;         // of the field's +0x14, and the most he may stand out
  float apart_across_wide = 6.f, off_the_goal_way = 55.f;
  float from_spot_squared = 42.25f;                   // 6.5 m
  float spot_short_of_end = 11.f, apart_across = 22.f;
  float ahead_margin = 8.5f, facing_the_spot = 65.f, clear_ahead = -12.f;
  float mate_turned = 55.f, mate_at_point_squared = 1.f;
  float event_age_s = 2.f, late_age_s = 1.5f, rounding = 0.5f;
  float look_wide = 120.f, look_far = 7.5f;           // 140A4E720's
  float spot_wide_margin_across = 3.f, clear_ahead_late = -8.f;
  float ask_within = 6.f, reach_margin = 2.f, opponent_margin = -8.5f;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::run_ruled_out
