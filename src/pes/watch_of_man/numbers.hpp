// Every number of the watch kept on a man (PES's 0x14063A490). Values are PES2021.exe's.
#pragma once
#include <cstdint>

namespace pes::watch_of_man {

struct Numbers {
  int recent_records = 2;
  float high_ball_m = 0.5f, wide_ball_m = 2;
  float slow_ball = 3;                       // of 0x14042D470's answer
  float a_third = 0.333333343f, rounding = 0.5f;
  float card_cm_per_m = 100;
  float far_bonus_deg = 30, cone_base_deg = 45, cone_more_deg = 45, cone_record = 3;
  float back_cone_deg = 60, back_cone_record = 6, back_cone_m = 100;
  float line_short_m = 2, wide_of_area_m = 3, area_near_share = 0.2f;
  uint32_t flag_from = 6, flag_span = 3;     // the team's number for a man, 6 to 9
  float level_slack_m = 10;
  uint8_t enough_behind = 3, some_behind = 2;
  float most_of_them = 0.6f;
  float same_deg = 1.1920929e-7f;
};

inline constexpr Numbers kPes{};

}  // namespace pes::watch_of_man
