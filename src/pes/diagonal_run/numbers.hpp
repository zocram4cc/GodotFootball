// The numbers of the diagonal run, by rule. PES's own values. Lengths are metres on the pitch, angles degrees, times seconds.
#pragma once

namespace pes::diagonal_run {

struct Numbers {
  // Who may.
  float man_turned_away = 120;     // the man on the ball facing further than this from our attack: nobody
  float look_ahead = 0.1f;         // seconds: where the ball is going
  float moving_turned = 115;       // he moves further than this off our attack: nobody

  float facing_off_course = 75;    // he faces so far from where he moves: nobody
  int motion_stopping = 7;         // OPEN: a man on the ball in this motion: nobody

  // The ball in front of a man.
  float wide_line_short = 2;       // he is no further than this inside the pitch's +0x4 line
  float ball_cone = 60, ball_reach = 5;

  // A run to a point (0x140614610).
  float point_again = 2.2f;        // seconds after his last diagonal

  // A run behind his marker (0x140614810).
  float inside_bonus = 20;         // off the measure of a man on the middle's side of the ball
  float marked_from = 0.2f, marked_to = 1.2f;  // seconds into his present order, marked, between these ...
  int tracked_least = 4;           // ... with 0x140A58320 at least this (OPEN)
  float still_up_to = 8;           // km/h: ... a faster man does not start
  float again = 3, after_other = 1;  // seconds after his last diagonal, and after his last 0x2F order
  float wide_beyond = 2;           // marked, not wider than the goal area's width and this
  float point_far = 50;            // 0x14059A1F0 of the place 0x140596C30 gives: not above it
  float room_cone = 80, room_reach = 20;

  // When it stops.
  float lasts = 0.2f;              // not before
};

}  // namespace pes::diagonal_run
