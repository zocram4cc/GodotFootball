// The numbers of the man for a cross. Values are PES's own, as the program holds them.
#pragma once

namespace pes::cross_mate {

struct Numbers {
  float goal_side_deg = 60;       // degrees: a man whom the ball is to reach within this of the way his team attacks is no man for a cross
  float ball_farther_m = 10;      // metres from the ball to him, at least
  float pass_difficulty = 1;      // no unit: the pass to him may not be harder than this (carrier_passes)
  float turned_deg = 135;         // degrees: how far from where the man on the ball faces he may be
  float opponent_farther_m = 10;  // metres: the nearest opponent to him has to be farther, when he does not see the goal at once
  float lane_length_m = 40;       // the lane from him towards the middle of their goal line
  float lane_width_m = 5;
  float lane_ahead_s = 0.5f;      // seconds ahead the lane is looked at
  float lane_free_for_m = 15;     // metres: an opponent in the lane has to be farther from him than this
};

}  // namespace pes::cross_mate
