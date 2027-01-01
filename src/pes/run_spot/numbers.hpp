// Every number of the search for a spot beside the ball to run to. Metres, degrees, seconds.
#pragma once

namespace pes::run_spot {

struct Numbers {
  float ahead_s = 0.3f;                  // the man of the ball is looked at where he will be
  float slow_step = 0.6944444f;          // per second; handed to PES's speed questions over the frame rate
  float target_near_squared = 4.0f;      // the ball man's own aim this near tells nothing
  float ahead_least_deg = 30.0f, ahead_most_deg = 150.0f;  // his way is across enough between these off the heading
  float moving_speed = 4.0f, turning_speed = 5.0f;         // handed to 0x1404C8DC0
  float lead_m = 10.0f;                  // how far along his way his side is judged
  float step_m = 2.0f;                   // between two spots tried, outward on each side
  float across_most_m = 12.0f;           // from where the ball man will be
  float touchline_margin_m = 5.0f;
  float from_me_m = 14.0f;
  float box_slack_m = 2.0f;
  float ball_clear_m = 8.0f;
  float box_half_m = 3.0f;               // the room looked at round a spot
  float near_carrier_m = 5.0f, near_squared = 64.0f;
  float off_aim_deg = 40.0f, off_aim_across_m = 2.0f;
  float predict_s = 0.5f;                // where the others will be
  float marker_along_m = 3.0f, marker_far_out_m = 14.0f, marker_across_m = 7.0f;
  float support_x_m = 8.0f, support_z_m = 10.0f;
  float least_room = 20.0f;              // the side's grid value a spot needs
  int wrong_side_penalty = 10;
  float no_score = -1.0f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::run_spot
