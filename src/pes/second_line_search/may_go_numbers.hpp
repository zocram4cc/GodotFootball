// The numbers of 0x14060CB50: may the second-line run go to this spot?
#pragma once

namespace pes::second_line_search {

struct MayGoNumbers {
  float mate_at_spot_m2 = 42.25f;      // squared metres: no mate stands this near the spot
  float mate_target_m2 = 36.0f;        // and no mate with such an order is going this near it
  float inside_turn_deg = 35.0f;       // inside pitch +0x1C his way differs from the ball's bearing to him by at least this
  float near_ball_m2 = 484.0f;         // 0x140A62180 kind 1: a man this near the ball ...
  float spot_near_ball_m2 = 576.0f;    // ... has a spot at most this far from it
  float lane_half_deg = 360.0f;        // handed to 0x140A53DA0
  float lane_m = 6.5f;
  float cone_deg = 40.0f;              // handed to 0x140A4FEA0 from him toward the ball
  float cone_m = 100.0f;
  float cone_extra = 6.0f;
};

}  // namespace pes::second_line_search
