// The numbers PES 2021 rates a pass to one mate with (0x1421174F0): how hard the ball is to play, and in which band the pass ends up.
// Metres, km/h, degrees.
#pragma once

namespace pes::pass_openness {

struct Numbers {
  float ahead = 60, sideways = 110;                  // degrees off the team's way, and off the way the passer is set
  float ball_slow = 10, ball_fast = 60;              // km/h: a moving ball is harder (squared)
  float pass_short = 10, pass_long = 30;             // m
  float with_the_ball = 90, against_the_ball = 150;  // degrees between the ball's way and the pass: against it is easy
  float gifted_keeps = 0.5f;                         // of the ball's part, with the skill bit 12
  int runs_motion_kind = 4;                          // 0x140A58320
  float run_slow = 16, run_fast = 28;                // km/h
  float turn_from = 60, turn_to = 130;               // degrees
  float ball_down = 0x1.bd2d76p-4f, ball_up = 1;     // m, the ball's height (PES's last bit, about 0.108686)
  float ball_weight = 2, run_weight = 1.5f, turn_weight = 1.5f;
  float passing_from = 80, passing_full = 99;        // ability: takes away up to
  float passing_takes = 0.3f;
  float untouched = 150;                             // what the opponents start from (0x142118700 lowers it)
  float band1 = 10, band2 = 40, band3 = 60, band4 = 100, band5 = 130;
};
inline constexpr Numbers kPes{};

}  // namespace pes::pass_openness
