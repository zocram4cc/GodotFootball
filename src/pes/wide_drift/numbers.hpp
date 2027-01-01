// The numbers of the drift of a man's place with the ball out wide (0x14062C5A0), read from PES's program. Lengths in metres, angles in degrees.
#pragma once
#include <cstdint>

namespace pes::wide_drift {

struct Numbers {
  int32_t registry_object = 187;     // of the manager's registry: directions (+0x2C, +0x30), a length (+0x14) and a least one (+0x88); OPEN what file
  float ball_wide_from_m = 14.0f;    // nothing nearer the middle
  float ball_wide_full_m = 17.0f;    // all of it from here
  float off_place_full_m = 7.0f;     // him to the point 0x140A489F0 holds for him: all of it up to here
  float off_place_none_m = 15.0f;    // none from here
  float across_deg = 270.0f;         // the direction the two ball angles are taken from
  float man_angle_full_deg = 90.0f;  // him seen from the ball, off that: all of it up to here
  float man_angle_none_deg = 110.0f;
  float place_angle_none_deg = 90.0f;  // the held point's angle, none from here
  float toward_deg = 200.0f, toward_other_deg = 340.0f;  // the direction turned to, by the side of the pitch
  float by_goal_line_m = 7.0f;       // near his own goal line the second drift fades
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::wide_drift
