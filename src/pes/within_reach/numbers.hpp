// The numbers of whether the man of 0x140A50E00 is within reach (0x14096F9A0), read from PES's program. Lengths in metres, angles in degrees.
#pragma once

namespace pes::within_reach {

struct Numbers {
  float facing_past_deg = 92.0f;      // his heading off the analysis' direction between the two must be more than this
  float steady_deg = 10.0f;           // heading, run and analysis' direction of a man agree within this
  float same_way_max_deg = 90.0f;     // the two headings
  float heading_speed = 0.6944444f;   // 2.5 km/h in m/s
  float slow_of = 32.7f, fast_of = 22.5f;  // given to 0x14043C430 for the two ends of my pace
  float pace_angle_deg = 90.0f;       // 90 to 180 by pace, handed to 0x140A92C80
  float lead_m = 2.5f;                // his place is led this far, and this much reach added
  float side_from_deg = 110.0f, side_full_deg = 150.0f;  // me off his heading
  float side_reach_m = 0.4f;
  float reach_m = 0.65f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::within_reach
