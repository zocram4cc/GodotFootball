// The numbers of 0x1406725F0: where a chance run goes when the ball is wide. All are read-only constants or immediates of the program.
#pragma once

namespace pes::chance_way_far {

struct Numbers {
  float carrier_value_limit = 25.0f;  // of the value per man at match+0x24710; above it no run. OPEN: what the value is
  // Near the goal line a man of kind 9 holds still
  float deep_line_m = 10.0f;        // he: within this of the end of the pitch
  float deep_ball_m = 18.0f;        // ball: within this of the end
  float deep_apart_m = 12.0f;       // across from the ball, more than this
  float deep_touch_m = 2.5f;        // and this near his touch line
  float apart_across_m = 12.0f;     // some runs need the ball within this across
  float onside_keep_m = 15.0f;      // short of the pitch's end
  // Mates already there
  float mate_along_m = 10.0f, mate_across_m = 8.0f;
  // How far short of the end the ball must still be
  float margin_m = 11.0f, margin_late_m = 7.0f, margin_carrier_slow_m = 5.0f;
  float carrier_room_deg = 70.0f, carrier_room_m = 3.5f;
  float carrier_off_way_deg = 50.0f;  // carrier turned further than this from the team's way: margin 5
  float smoothing = 0.6944444179534912f;  // per second, over the frames a second
  float speed_full = 100.0f, speed_per_frame = 22.5f;  // full / (frames a second * this): metres a frame
  float behind_ball_m = 5.0f, ahead_of_ball_m = 5.0f;  // 0x140A4C720's margins (-5 and +5)
  float across_max_m = 24.0f, across_min_m = 6.0f;
  float wide_bearing_deg = 25.0f;
  float open_deg = 80.0f, open_m = 8.5f;
  // Lines of the passes
  float lane_height_m = 10.0f;  // added to and taken from the ball's z for the two lanes
  float opponent_way_speed = 18.055557250976562f, opponent_lane_speed = 19.44444465637207f;  // 65 and 70 km/h in m/s; 0x14069CD40
  float ahead_seconds = 0.5f;
  float running_turn_deg = 100.0f, running_share = 0.8f;
  float degrees = 57.2957763671875f, full_turn_rad = 6.2831854820251465f;
  float own_way_deg = 45.0f, own_way_across_m = 10.0f;
  float turn_running_deg = 75.0f;
  float place_apart_m = 7.5f, stay_across_m = 17.0f;
  float ball_middle_m = 27.0f;
  float defence_deg = 50.0f, defence_beyond_m = 5.5f;
  float around_deg = 360.0f, around_m = 7.5f;
  float lane_clear_squared = 12.25f, no_lane = 10000.0f, off_segment = 1000.0f;
};

}  // namespace pes::chance_way_far
