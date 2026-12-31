// The numbers PES 2021 marks with, those of the pass itself and of handing a man over (0x140534A20, 0x1405346E0). Written in the program.
#pragma once

namespace pes::marking {

struct Numbers {
  int look_ahead_divides_second = 6;  // the opponents are ordered by where they are a sixth of a second on
  int throw_in_supporter_first = 10000;
  // Handing an opponent from one man to another waits, the shorter the better the man plays with the captain.
  float longest_wait_frames = 60;
  float full_wait_fit = 10, no_wait_fit = 50;  // the fit 0 to 99; above the second the change is at once
  int unrated_fit = 99;                        // no captain on the pitch

  // The back line's depth: the men of it so near the offside line, more the farther the ball is past it.
  float back_line_near = 6, back_line_near_more = 6, back_line_ball_past = 30;

  // Who needs a marker.
  float look_ahead_seconds = 0.1f;
  float wide_beyond_the_box = 4, both_sides = 2;  // metres from the ball to either side: the box's half width and so much, twice
  int kick_off_seconds = 15;                      // the start of a half
  float marked_adds_facing = 10;                  // degrees
  int pressers_enough = 3;
  float near_adds_angle = 50;                     // times how near he is (0x140529490)
  float near_marked = 0.7f, near_unmarked = 1;
  float left_from = 10, left_from_line = 8;       // metres from the man on the ball, and from our back line
  float in_his_view = 135;                        // degrees from the way he faces
  float before_the_box = 5;                       // m short of the box's line a wide man is taken
};
inline constexpr Numbers kPes;

}  // namespace pes::marking
