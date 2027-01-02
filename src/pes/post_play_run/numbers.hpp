// The numbers of the post play, to read and to tune, by rule. PES's own values. Lengths are metres on the pitch, angles degrees, times seconds,
// speeds km/h.
#pragma once

namespace pes::post_play {

struct Numbers {
  // Who may.
  float lost_carrier = 42.25f;       // 0x1404C8E60 of the man on the ball above it (a squared distance, INF): nobody
  float box_of_the_urged = 14;       // urged on: a forward so near the ball along the pitch ...
  float box_of_the_urged_across = 20;  // ... and across may

  // Back to lay it off.
  float just_passed_to = 1;          // seconds: not while a pass to him is so fresh
  float shadow = -10;                // 0x140A4C9A0's margin
  float short_of_the_box = 7;        // without time on the ball he must be so near the box line
  float again = 0.5f;                // seconds after his last post play
  float behind_the_ball = 3;         // the ball must be so far behind him, unless urged
  float ball_short_of_box = 2;       // and not further past the box line
  float moving_up = 75, facing_up = 90;  // degrees off our attack: running and looking that way ...
  float sprint = 22.5f, sprint_share = 0.9f;  // ... faster than this share of it he has no post to hold
  float marker_in_front = 120, marker_within = 4;  // 0x140A53DA0: his marker in this cone
  float marker_behind_cone = 24;     // degrees between the ball-to-him and him-to-marker bearings
  float marker_tight = 6;
  float marker_ahead_across = 3;     // else the marker is level with him or behind, within this each way
  float past_the_box_edge = 2.5f;
  float ball_far = 20, ball_near = 6;
  float turned_from_goal = 70;       // the ball's way to him so far off our attack: only urged on ...
  float deep_enough = 3;             // ... and within this of the box line
  float straight_ahead = 15;         // the passer's way to him so near our attack: not with a man in it ...
  float ahead_cone = 50, ahead_reach = 7;
  float passer_turned = 90;          // the passer facing so far from him: not with a man there
  float passer_cone = 120, passer_reach = 6;
  float way_cone = 40;               // opponents on the way to him, and on the way past his marker
  float lane_degrees = 80, lane_width = 2;
  float sideways_from = 60, sideways_to = 120;  // running across
  float running = 10;                // km/h
  float turning_away = 95, away_cone = 60;
  float goal_side_cone = 40, goal_side_reach = 100;

  // For a cut-back.
  float before_the_box = 10;         // the man on the ball between the box line and so far before it
  float out_beyond_goal_area = 10;   // and so far beyond the goal area's width at most
  float carrier_moves = 10;          // km/h
  float to_the_line = 65;            // degrees: looking and running towards the touchline's side
  float central = 15;
  float carrier_ahead = -2;          // 0x140A4C720's margin
  float man_before_the_box = 8;
  float room_cone = 90, room_reach = 20;
  float marked = 80;                 // 0x14044E020 below it

  // For a long ball.
  float carrier_from = -25, carrier_to = 5;  // up the pitch
  float carrier_wide = 12;
  float carrier_looks = 75;
  int first_ability = 0x28, first_least = 0x55, second_ability = 0x31, second_least = 0xB9;  // OPEN which abilities
  float apart_across = 45;
  float from_halfway = 15;
  float apart_along = 15;
  float pass_from = 20, pass_to = 47;  // how far from the man on the ball

  // When it stops.
  float lasts = 3.5f, at_least = 1;
  float long_ball_far = 40, cut_back_far = 20, cut_back_past_box = 3, cut_back_goal_area = 2;
  float ball_gone_past = -2.5f;
  float marker_close = 4.5f;
  float opponent_on_him = 1.5f;
  int holding_motion = 0x48;         // OPEN what the motion is
  float ball_far_from_him = 20, ball_on_him = 4;
  float passer_looks_away = 110;
};

}  // namespace pes::post_play
