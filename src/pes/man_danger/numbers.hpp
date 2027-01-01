// The numbers of how dangerous a man of the side with the ball is. Values are PES's own, as the program holds them.
#pragma once

namespace pes::man_danger {

struct Ramp {
  float full, none;  // 1 at `full` or beyond it on that side, 0 at `none`, straight in between
};

struct Numbers {
  Ramp goalward_deg{40, 90};     // how far from the way to the goal he stands, seen from the ball
  Ramp ahead_deg{40, 90};        // how far from the way of the attack he stands, seen from the ball
  Ramp from_ball_m{10, 25};
  Ramp ball_wide_m{25, 15};      // metres the ball is from the middle line
  Ramp short_of_line_m{8, 15};   // metres he is short of the line
  Ramp holder_faces_deg{5, 130};  // how far the holder is turned from him
  Ramp ball_reach_m{20, 40};     // from the ball, with a holder
  float faced_part = 0.8f;
};

}  // namespace pes::man_danger
