// The numbers of the marking rate (0x1406216A0), each PES's own.
#pragma once

namespace pes::mark_rate {

struct Numbers {
  float step_m_s = 0.69444442f;        // 2.5 km/h
  float full = 100.0f;                 // the most, and what "must be marked" gives
  float near_box_m = 8.0f;             // short of the box's front
  float set_piece_deep_m = 15.0f;      // short of the box's front
  float angle_off_heading_deg = 30.0f;
  float facing_full_deg = 80.0f, facing_none_deg = 160.0f;
  float ball_near_m = 8.0f, ball_far_m = 15.0f;
  float line_kept_share = 0.5f;        // when the team's flag +0xB8A3 is set
  float gift_floor = 60.0f, gift_span = 40.0f;  // of 100, by 0x140A58550
  float his_own = 50.0f;               // the man the team's order 3 gives him
  float dangerous = 80.0f;             // at least this for a man 0x140A64260 names
  float restart_near_m = 18.0f, restart_far_m = 35.0f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::mark_rate
