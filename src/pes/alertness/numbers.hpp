// The numbers of how alert a man is (INF what PES calls the level). Values are PES's own, as the program holds them. Distances squared.
#pragma once

namespace pes::alertness {

struct Numbers {
  // With the byte 0x1775 of the match at 11: by the distance to the ball alone.
  float still_squared = 36, walk_squared = 144, brisk_squared = 324;
  // Nobody yet decided: near the ball.
  float carried_near_squared = 225, near_squared = 49, very_near_squared = 64, loose_near_squared = 400, far_squared = 1225;
  float opponent_far_squared = 100, ball_high_m = 3, ball_up_m = 4;
  // The distance as it is judged, made farther (1), by what is going on.
  float loose_adds = 64, loose_beside_squared = 49, event_old_s = 0.2f;
  float towards_deg = 45, side_adds = 25, holder_squared = 900;
  float level_two_squared = 36, level_two_later_squared = 16, level_three_squared = 81, level_three_later_squared = 49;
  float before_box_m = 3, own_end_adds = 25, still_below = 25;
  float turned_deg = 150;
  float at_his_target_squared = 9, by_the_ball_squared = 225, crowded_squared = 56.25f;
};

}  // namespace pes::alertness
