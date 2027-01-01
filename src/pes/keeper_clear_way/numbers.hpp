// The numbers of the clearing rules; PES's values.
#pragma once
#include <cstdint>

namespace pes::keeper_clear_way {

struct Numbers {
  int ways = 32;          // directions looked at
  float apart_deg = 11.25f;  // between two of them
  float half_turn_deg = 180.0f, turn_deg = 360.0f;
};

}  // namespace pes::keeper_clear_way

namespace pes::keeper_clear_way {

// The course test (0x14063D2F0): how hard the ball is sent, how high, how wide it is searched.
struct Course {
  float speed, loft, reach;
};

// The numbers of the way a clearance goes (0x142108630).
struct ClearNumbers {
  float none = -1.0f;                 // the answer when no way is found
  float half_turn_deg = 180.0f, turn_deg = 360.0f;
  float high_share = 3.0f;            // a ball above two thirds of the keeper's height is high
  float high_ball_m = 3.0f;           // and one falling from above this
  // A high ball without an aim flag: he clears it without looking for men.
  float in_front_deg = 30.0f, moving_over = 15.0f, still_facing_deg = 45.0f, off_line_deg = 30.0f;
  float corner_in_m = 4.0f, corner_pull_deg = 40.0f, corner_add_deg = 90.0f;
  // Men to clear to.
  int men = 11;
  float man_ahead_at_least_m = 25.0f;
  float turn_limit_deg = 120.0f, turn_limit_slow_deg = 70.0f, turn_limit_other_deg = 90.0f;
  int body_kind_slow = 4;             // what 0x140A58320 answers; OPEN: its name
  float off_kick_way_deg = 40.0f;
  Course at_man_own{35.0f, 2.0f, 6.0f}, at_man_theirs{35.0f, 2.0f, 6.0f}, past_man{35.0f, 20.0f, 15.0f};
  float past_man_m = 20.0f;
  // The two corners of a line just short of the other goal line.
  float short_of_line_m = 5.0f;
  float corner_speed = 35.0f, corner_speed_keeper = 45.0f;
  float first_corner_turn_deg = 150.0f, corner_loft = 2.0f, corner_reach = 6.0f;
  float beyond_m = 15.0f, beyond_wider_m = 5.0f, beyond_loft = 15.0f, beyond_reach = 25.0f;
  // The sweep of the half circle in front.
  int sweep_steps = 20;
  float sweep_step_deg = 9.0f, sweep_start_deg = 90.0f;
  float sweep_turn_limit_deg = 135.0f, sweep_turn_limit_moving_deg = 100.0f, sweep_moving_over = 20.0f;
  float off_centre_deg = 90.0f;
  Course sweep_own{20.0f, 1.0f, 6.0f}, sweep_theirs{40.0f, 1.0f, 10.0f};
};

}  // namespace pes::keeper_clear_way
