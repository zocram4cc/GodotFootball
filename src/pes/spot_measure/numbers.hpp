// The numbers of the ruling out of a spot wide by the box (0x140671440).
#pragma once

namespace pes::spot_measure {

struct Numbers {
  float heading_off_deg = 30.0f;
  float ball_inside_box_side_m = 4.0f;
  float at_ball_m2 = 30.25f, near_ball_m2 = 144.0f;
  float level_with_ball_m = 7.0f, level_with_spot_m = 3.0f;
  float straight_deg = 14.0f, turned_from_spot_deg = 35.0f;
  float opponent_margin_m = 4.0f;
  float wider_than_ball_m = 2.0f, apart_from_spot_m = 4.0f, spot_off_heading_deg = 50.0f, inside_touchline_m = 6.0f;
};

inline constexpr Numbers kStock{};

}  // namespace pes::spot_measure
