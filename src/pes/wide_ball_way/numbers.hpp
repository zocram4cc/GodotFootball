// The numbers of 0x140605570: a man goes with the ball out wide. Lengths in metres, angles in degrees. Read from PES's program.
#pragma once
#include <cstdint>

namespace pes::wide_ball_way {

struct Numbers {
  int32_t registry_object = 195;          // its byte +0xD7 switches the run on (OPEN what file)
  int32_t pass_kind_out = 2;              // of 0x140A3E190 (OPEN)
  float ball_off_side_line_m = 7.5f;
  float gap_m = -5.0f;                    // 0x140A4C9A0 must say yes with this (OPEN what it asks)
  float deep_zone_m = 18.0f;              // from the goal line: there 0x140A4F1E0's answer is dropped
  float ball_wide_m = 13.0f;
  float line_margin_zone_m = -15.0f, line_margin_m = -20.0f;  // the ball against their line
  float team_way_off_deg = 27.0f, team_way_off_zone_deg = 35.0f;  // me-to-ball must be this far off the team's way
  int32_t count_too_many = 3;             // of 0x1405975C0
  int32_t positions_out = 3;              // position numbers up to this never go
  float place_across_m = 12.0f, place_ball_wide_m = 15.0f;
  float their_margin_m = -10.0f;
  float passer_margin_m = -2.0f;
  float across_max_m = 12.0f, across_max_open_m = 20.0f;  // me to the ball across: by the analysis' byte for the passer
  float beyond_ball_m = 7.0f;             // the point this far across past the ball, away from the man
  float way_deg = 80.0f, way_reach_m = 20.0f, way_extra_m = 3.0f;  // 0x140A4FEA0 from the man
  float gap_further_m = -12.0f;
  float by_the_line_m = 3.0f;
  int32_t state_taken = 39;               // a mate in this state on that side (OPEN)
  float mate_across_m = 5.0f, mate_along_m = 8.0f;
  float mate_by_point_m = 5.5f;
  float mate_gap_m = -7.0f;
  float mate_near_point_m2 = 49.0f;
  float mate_level_m = 6.0f;
  float mate_heading_off_deg = 35.0f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::wide_ball_way
