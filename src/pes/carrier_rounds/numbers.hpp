#pragma once

#include <cstdint>

namespace pes::carrier_rounds {

struct Numbers {
  // --- the round of the thoughts
  int thoughts = 25;             // kinds of thought
  int every_frame = 3, sometimes = 4;  // bits of the due flags: which, OPEN

  // --- a through ball or else in his mind: may he hurry (degrees his carry turns)
  float level_zero_turn = 30.f;
  float level_three_turn = 90.f, level_three_turn_unflagged = 120.f;
  float level_four_turn_one = 120.f, level_four_turn_two = 90.f;
  uint32_t level_four_twice = 2;
  float other_turn_first = 120.f, other_turn = 30.f, other_turn_unflagged = 60.f;
  float facing_turn = 30.f;

  // --- what he sees
  int due_to_goal = 8, due_passes = 6, due_record = 1;  // bits of the due flags
  float near_goal_squared = 900.f;     // m2: 30 m from the goal's middle
  uint32_t ahead_divisor = 3;          // he looks a third of a second ahead
  float lane_width = 60.f, lane_margin = 5.f;  // arguments of the lane to goal (0x14063DD20): meaning OPEN
  float facing_goal = 60.f, facing_goal_flagged = 90.f;  // degrees
  float own_third_share = -2.f, thirds = 3.f;  // behind -2/3 of the half length: deep in his own end
  int last_option = 3;                 // argument of 0x142118CB0: OPEN
};

}  // namespace pes::carrier_rounds
