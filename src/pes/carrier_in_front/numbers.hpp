// Every number of the pass to a mate in front of the goal, with its meaning. PES's own; the place to change them. Metres and degrees.
#pragma once

namespace pes::carrier_in_front {

struct Numbers {
  struct {
    float length = 20, angle = 80, width = 1;
  } way_to_goal;                   // free: he goes on himself
  float difficulty = 1;            // of the pass into his space
  float nearer_than = 30, farther_than = 5;
  int openness = 2;                // 0 to 5
  float open_enough_within = 15;   // with just that
  // How far he may turn for it; any way for a mate nearer than this.
  float any_way = 10, turned = 90;
  int low_pass = 70, one_touch_pass_adds = 20;
  float turned_first_time = 116.99999237060547f;  // the ball still comes to him, and his Low Pass is over that. PES's number: one step under 117
  float alone_squared = 25, turned_alone = 140;  // he has the ball, and no opponent is nearer than 5 m
  float ahead_s = 0.5f, goal_within = 15;        // the mate, half a second later, straight in front of the goal
};
inline constexpr Numbers kPes;

}  // namespace pes::carrier_in_front
