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

  // Fit to break away (0x140615180).
  float deep_margin = 10;          // wide, the man on the ball is deep from the box line less this
  float carrier_looks = 100;       // degrees off our attack

  // At a point (0x140615770).
  float crowd_value = 9;           // the analysis' value of the man it is run off: not above (OPEN what)
  float past_box = 1;
  float level_across = 3.5f, widest = 10, apart_along = 9;
  float in_front_cone = 140, in_front_reach = 10;
  float near_him = 100, him_looks = 100;  // squared metres; degrees
  float his_cone = 50, his_reach = 4;
  float gone_past = -3.5f;         // 0x140A4C9A0's margin
  float marker_near = 16;          // squared metres
  int asked = 10;                  // handed to 0x140A63950 (OPEN)
  float sheet_across = 2;

  // Must end (0x140695800).
  float ball_along = 25;           // further from the ball along the pitch
  float sheet_leave = 3;
  float past_margin = 0.8f;        // 0x140A4C9A0's margin past the pitch's +0x20 line
  float other_side_from = 100;     // squared metres: from so far, heading across the ball
  float other_side_margin = -2.5f;
  float pass_looks = 100;          // degrees: the man on the ball facing so far from him
  float marked_far = 400, marked_turned = 120, marked_ahead = 3;
  float near_ball = 144;           // squared metres: within it he runs on
  float under_way = 0.7f;          // seconds
  float under_way_margin = -3;
  float sprint = 22.5f, sprint_share = 0.7f;  // km/h
  float turned = 120;

  // The worth (0x140613910); the rest of its numbers are PES's settings (diagonal.hpp).
  float point_worth = 100;         // a man of a run to a point
  float short_of_defenders = -8;   // 0x140A4C9A0's margin: a defender not so far up may not
  float ahead_least = 1, ahead_least_marked = -3;  // further up than the ball by this
  float end_short = 2.5f;          // not nearer the pitch's +0x20 line
  float line_least_urged = 8;      // not further ahead of the ball, graded on
  float touchline_near = 8;
  float soon = 0.1f;               // seconds: where the ball will be
  float room_from = 5, room_to = 14;  // from the other side's line: the ring he may be in widens
  float apart_when_fit = 15;       // across, from the ball to be
  float close_to_ball = 56.25f;    // squared metres
  float beaten_cone = 60, beaten_reach = 7.5f;
  float carrier_sheet = 2;

  // The lane (0x140613620).
  float lane_short_of_box = 10;
  float lane_fast_m_per_hour = 18000, lane_moves = 10;  // from the first he needs nothing more; km/h
  float lane_to_line = 55, lane_from_attack = 115;

  // Set elsewhere (0x140615380).
  float set_speed = 100, set_speed_over = 22.5f;  // metres a tick from these over the frames a second
  float set_up_the_pitch = 80, set_back = 120;    // degrees off our attack
  float set_by_along = 3, set_by_least = 1, set_by_across = 3;
  float set_off_the_ball = 12.25f;  // squared metres
  float set_left = 4.5f;            // metres left of his run
  int set_tracked = 3;
  float set_going = 75, set_past_ball = 35, set_cone = 40, set_reach = 8;

  // The side he runs to (0x1406962C0).
  float side_wide = 4, side_deep = 10;  // the man on the ball so wide and within this of the box line

  // Level beside the ball (0x140696BA0).
  float beside_along = 3, beside_across = 3, beside_ahead = 1, beside_wide = 6;
  float beside_up_the_pitch = 75, beside_sprint_share = 0.8f;

  // When it stops.
  float lasts = 0.2f;              // not before
};

}  // namespace pes::diagonal_run
