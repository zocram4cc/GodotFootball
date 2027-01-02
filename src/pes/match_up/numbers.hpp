// The numbers PES 2021 decides with what the man told to face the carrier does (0x1406295A0). Metres, degrees and seconds; "own frame": x from
// the halfway line toward the goal his team attacks. All of them are written in the program.
#pragma once
#include "../bands.hpp"

namespace pes::match_up {

struct Numbers {
  float at_his_depth = 5;                        // the odd mode: within so much of his point's z he presses
  float presses_near_the_ball = 25;              // a team-mate who presses so near the ball is pressing already
  // the carrier caught in his own motion
  float caught_within_squared = 9;               // 3 m from the ball
  float caught_seconds = 0.4f;                   // so long before his motion is over
  // the first minutes of a half, a team at its most aggressive
  int early_minute = 25, early_minute_second_half = 60;
  int early_men = 5;
  // who is nearer the ball
  float nearer_by = 1, nearer_by_loose = 5;      // loose: nobody has it
  float at_the_ball = 1;                         // so near, any lead will do
  int all_out_men = 3;                           // all forward: the first of the list go
  int ball_held_seconds = 2;
  float ball_close = 3;
  float past_him = 3;                            // the ball so far beyond him
  float ball_high = 15;                          // tight marking or the top level: the ball so far in front of our box's line
  int top_level = 6;
  float shot_within = 3;
  int recent_seconds = 5;                        // since the ball's last event
  float press_tired_seconds = 0.5f;              // a press just begun is kept
  float by_our_box = 5;                          // the ball or he so near our back line, within the box's width
  float high_ball = 3;
  // turning: a man at speed whose point lies far off his heading stands off
  Band turning_speed{11, 22};                    // km/h
  float turn_at_speed = 45, turn_more_slow = 20;  // degrees allowed
  // does he get to the ball first?
  Band ball_deep{-2, -1};                        // in thirds of the half length: how deep the ball is
  float deep_margin = 5;                         // frames, for a deep ball
  float tight_seconds = 0.13f, box_seconds = 0.2f;
  float facing_him = 120;                        // degrees between his heading and the carrier's way to him
  float carrier_off_the_ball = 1.5f, as_near_as_him = 3;
  float beyond_halfway = 10;                     // the third press setting
  float own_goal_near_squared = 1600;            // 40 m: the line to measure from is the one to the goal
  // standing off to one side of the carrier's way
  float past_by = 4;
  Band beside_squared{1.9599999f, 6.25f};             // 1.4 m to 2.5 m from the ball
  float off_line = 45, off_line_more = 45;       // degrees allowed, more the nearer
  // is he covered?
  float cover_near = 15;                         // a team-mate so near him
  Band cover_deep{5, 15};                        // m in front of our box's line: how far the cover may be widens
  float cover_radius = 6, cover_radius_more = 6;  // from the ball
  float cover_cone = 90, cover_cone_pressing = 15, cover_cone_by_our_box = -40;
};
inline constexpr Numbers kPes;

}  // namespace pes::match_up
