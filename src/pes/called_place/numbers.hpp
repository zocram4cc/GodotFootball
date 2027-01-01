// The numbers of where a called run may go. Values are PES's own, as the program holds them.
#pragma once

namespace pes::called_place {

struct Numbers {
  int word = 30;                     // his side's word for him with which there is a call at all
  float by_goal_area_m = 3;          // beyond the goal area's half width
  float outside_area_m = 2;          // beyond the penalty area's half width
  float from_ball_across_m = 5;      // metres across between the place and the ball, at least
  float ahead_s = 0.5f;              // he is taken where he will be so soon
  float off_the_attack_deg = 40;     // the way to the place is turned at least so far from the way of the attack
};

}  // namespace pes::called_place
