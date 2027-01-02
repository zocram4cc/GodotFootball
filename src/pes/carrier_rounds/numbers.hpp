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

  // --- how much time the attack gives him (1 plenty .. 4 none)
  float full_circle = 360.f, half_circle = 180.f;
  float turned_from_course = 100.f;    // degrees between two of his directions: less than this and he is done
  float other_goal_margin = 10.f;      // added to a value of the view before the comparison
  int team_plan_pressed = 2;           // a value of the team plan from which he has little
  float ahead = 30.f;                  // metres along the attack looked at
  float lane_share_of_field = 2.f, lane_angle = 60.f, first_there_extra = 3.f;  // arguments of the search for who gets there first
  int early_period = 3, late_period = 7;  // values of the match at +0x1168
  uint32_t early_minutes = 40, late_minutes = 10;
  int staff_value = 5;                 // argument of 0x1408C9DF0: OPEN
  float sector_angle = 90.f, sector_extra = 5.f, sector_length = 100.f;
  int side_value_below = 3, kind_of_teams = 1;  // both OPEN

  // --- where a plan heads
  float goal_line_short = 2.f;         // metres short of the goal line: the usual target
  float third = 3.f;                   // a third of the half length
  float ramp_full = 2.f;
  float forward_metres = 20.f;         // plan 3: this far ahead of him
  float first_mark_share = 0.1f;
  float halve = 0.5f;
  float deep_lean = 0.3f;              // plan 4
};

}  // namespace pes::carrier_rounds
