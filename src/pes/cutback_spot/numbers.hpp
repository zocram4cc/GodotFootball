#pragma once
#include <cstdint>

namespace pes::cutback_spot {

struct Numbers {
  // The man against the ball along the pitch (0x140A4C720's margins) and across it.
  float not_ahead_m = 1.0f, not_behind_m = -7.0f, across_m = 10.0f, level_across_m = 2.5f;
  float running_degrees = 45.0f, running_speed = 22.5f;  // what 0x14043C430 is given
  float pace_m_s = 0.6944444179534912f;
  float wing_extra_m = 3.0f;  // past the field's +0x14: the ball is wide
  float wide_across_m = 5.0f, wide_margin_m = -6.5f, spot_wide_m = 8.0f;
  float ball_inside_m = 7.0f, ball_short_m = 10.0f;  // the field's +0x4 and +0x18
  float spot_m2 = 484.0f, ball_m2 = 144.0f, ahead_margin_m = -5.0f;
  float face_degrees = 70.0f, face_other = 30.0f;  // what 0x140A4E720 is given
  float edge_m = 1.0f, mate_m2 = 64.0f, mate_margin_m = -12.0f;
  uint8_t lane_free = 100;  // of the lane's byte; below it the lane is taken
  int lanes_each_side = 3, last_lane = 33;
  int32_t kind_wing = 9, kind_mid = 7;
};

}  // namespace pes::cutback_spot
