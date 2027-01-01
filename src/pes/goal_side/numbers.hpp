// The numbers of 0x140526430: how far off the goal side of a man a place is, in degrees.
#pragma once

namespace pes::goal_side {

struct Numbers {
  float near_squared = 225.0f, far_squared = 1225.0f;  // of the man to the goal: 15 and 35 m
  float near_cone_deg = 10.0f, middle_cone_deg = 30.0f, far_cone_deg = 60.0f;
  float close_extra_deg = 50.0f;  // all of it within 1 m of him, none from 2 m
  float close_full_m = 1.0f, close_none_m = 2.0f;
  float full_deg = 360.0f, half_deg = 180.0f;
  float full_rad = 6.2831854820251465f, degrees = 57.2957763671875f;
};

}  // namespace pes::goal_side
