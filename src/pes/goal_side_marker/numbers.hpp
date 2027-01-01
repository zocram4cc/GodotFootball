// Every number of "is he marked goal side, away from a deep ball?". The values are PES 2021's. Metres and degrees.
#pragma once

namespace pes::goal_side_marker {

struct Numbers {
  float ball_past_the_box_line = 2;
  float across_in_the_box = 10;      // with the ball inside the box's width he must be so far from it across
  float off_the_attack = 75;         // seen from the ball, at least so far off the way of the attack
  float cone = 90, reach = 7;        // the nearest opponent goal side of him: in this cone
  float wide_cone = 120, near_reach = 5;  // or in this one
  float short_of_goal_area_line = 5; // farther back than this:
  float opponent_off_on_the_ball_side = 30;  // an opponent on the ball's side of the way of the attack, at most so far off it
  float past_the_box_line = 1;       // from here on, outside the posts and on the ball's side:
  float opponent_off_least = 35;     // an opponent no wider than he is must be so far off the way of the attack
};

inline constexpr Numbers kPes{};

}  // namespace pes::goal_side_marker
