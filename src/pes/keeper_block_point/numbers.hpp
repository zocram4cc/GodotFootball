// The numbers of where a keeper blocks. PES's own values. Lengths m, angles degrees.
#pragma once

namespace pes::keeper_block_point {

struct Numbers {
  float skill_from = 40, skill_full = 99;       // of an ability (OPEN which): the share of a long block
  float height_scale = 180;                     // cm: his height over this is handed to PES's reach table
  float ball_look = 1.5f;                       // a second over this: frames ahead for the ball's way, at most a sixth of a second
  float goal_behind = 1;                        // m behind the goal line
  float slow_run = 0x1.638e38p-1f;              // m a second
  float reach_per_metre = 1.2f;                 // frames more for each metre to the ball
  float on_the_post_side = 6;                   // degrees between the ball's angles to the two posts
  float in_line = 16;                           // degrees off the line from the ball to the goal behind
  float square = 90, back = 180, turn_share = 3, half = 0.5f;
  float past_the_run = 0.1f;                    // m
  float speed_low = 15, speed_full = 30;        // of 0x140477130 (INF: how fast he moves)
  float run_cone = 50, run_cone_less = 20;      // degrees
  float reach = 1.5f, reach_high = 2.5f;        // m
  float near_least = 0.8f, facing_most = 25;    // m and degrees
  float length_least = 0.5f, length_most = 2;   // m
  float ball_off_ground = 0.5f, high_most = 2.5f, long_block = 1.5f;  // m
  float turn_by = 10;                           // degrees
  float facing_aim = 10, facing_to_aim = 15, aim_step = 3;  // degrees
  float low_divisor = 10;                       // the block's height is the distance over this
  float on_the_spot = 0.3f, spot_share = 0.25f, spot_most = 1.5f;  // m
  float turn_most = 20, off_spot_most = 1;      // degrees and m
  float stand_within = 3.5f;                    // m
  float carrier_in_line = 5;                    // degrees
  float give_up_beyond = 3;                     // m
};
inline constexpr Numbers kPes;

}  // namespace pes::keeper_block_point
