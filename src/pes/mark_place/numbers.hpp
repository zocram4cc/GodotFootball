// The numbers of where a marker stands, to read and to tune. PES's own values. Lengths are metres on the pitch, angles degrees, times seconds.
// INF: what the number is for is read from how it is used, not known.
#pragma once
#include <cstdint>

namespace pes::mark_place {

struct Numbers {
  // How often he looks at his man again: every `look_every[i]` frames, the first i whose ability he is above. The ability is one of the
  // player's (OPEN which, INF: marking).
  uint8_t look_always_above = 95;                     // above it he looks every frame
  uint8_t look_above[3] = {90, 80, 70};
  uint8_t look_every[4] = {2, 4, 6, 8};               // frames; the last for anybody weaker
  uint8_t look_told_every = 2;                        // frames at the least under two instructions (INF)
  int look_level_argument = 2;                        // which of the level's numbers is added to the frames (OPEN)

  // Whether he has his man in view.
  float view_near = 2.5f, view_near_angle = 150;      // m and degrees: closer than this, his man counts unless behind him

  // His man not looked at: he goes on as that man last ran.
  float slow_run = 0x1.638e38p-1f;                    // m a second (0.69): a slower man counts as standing
  float run_seconds_per_100m[4] = {72, 32.7f, 22.5f, 12.9f};  // by that man's speed level 1 to 4: 1.4, 3.1, 4.4 and 7.8 m a second
  float percent = 100;                                // PES's scale: a run is 100 m over fps times the seconds above, a frame
  float stand_below = 72, stand_share = 0.5f;         // a run under half of level 1's does not move him
  float run_square = 90;                              // degrees off the way we attack that a followed run is turned to at most
  float beyond_the_line = 2;                          // m beyond the team's line (or the depth he kept) that he follows

  // With the ball ours he keeps a man from goal side.
  float keep_off = 7;                                 // m off his man
  float inside_from = 2, step_inside = 0.6f;          // m: wider than the first, his man's side is shaded in by the second
  float across_from = 20, across_full = 70, across_end = 110, across_back = 160;  // degrees off our attack: fully across between the middle two
  float step_straight = 8, step_across_less = 5;      // m a step toward the place: 8 along the pitch, 3 across it

  // Where his man will be.
  float look_ahead = 0.2f;                            // s
  float turned_away = 45;                             // degrees between his run and where his body goes: then he is taken where he stands
  float turned_step = 0.1f;                           // m a frame given him instead along where his body goes (INF)
  int full_speed_level = 4;                           // of the player's speed levels
  float facing_our_way = 60;                          // degrees to their heading under which a man at full speed counts as going forward
  float least_run_forward = -0.1f, least_run_near = 3.5f, least_run = 0.1f;  // a slow run at goal is made this much
  float slow_across = 0.05f, across_apart = 2;        // m a frame and m: then his run across is counted twice
  float square = 90;                                  // degrees

  // How much of his run is added to the place at the end: half a second's, less for a man near the corner of our box or on the line.
  float run_share_of_a_second = 0.5f;
  float less_per_second = 24;                         // the frames that may be taken off: a second's frames over this
  float less_full = 5, less_none = 15;                // m: behind our box line by the first all is taken off, in front by the second none
  float less_behind = 3;                              // m behind the back line's x over which the other reduction grows (INF)
  float rate_percent = 100;                           // the rate is a percentage

  // At a set piece: a step goal side of him.
  float in_front_of_goal = 5;                         // m from the middle line of the pitch, on the kick's side
  float toward_kick = 8;                              // degrees the step is turned there
  float step_least = 0.65f, step_more = 1.75f;        // m: up to 2.4 the nearer our box his man is
  float step_ramp_from = 6;                           // m from the far goal line where the step starts to grow
  float fast_at_goal = 2.2f;                          // m at the least for a fast man making for goal
  int fast_level = 3;                                 // speed level from which a man counts as fast
  float making_for_goal = 90;                         // degrees off their heading
  float corner_room = 10;                             // m from a corner nobody stands

  // The place against the ball: room goal side of him.
  float room_upfield = 6, room_less_near_goal = 4;    // m: 6 upfield down to 2 near our goal
  float near_goal_from = 20;                          // m from halfway toward their goal where the room starts to shrink, to our box line
  float press_from = 4, press_full = 10;              // s of the team's press timer over which pressing shrinks it (INF)
  int just_changed = 4;                               // s since the ball's last event
  float last_man_room = 0.8f;                         // m for our last man on the line
  float next_man_near = 1, next_man_far = 3;          // m the next man stands off the line: over which that applies
  float turned_full = 90, turned_none = 150;          // degrees the man on the ball faces away from our man's opponent
  float held_room = 1;                                // m
  float watched_full = 60, watched_none = 120;        // degrees, the same under the other instruction
  float watched_near = 8, watched_far = 15;           // m between them
  float ball_low = 5, ball_high = 10;                 // m behind and in front of our box line: how far upfield the ball counts
  float watched_room = 3;                             // m more at the most
  float pressing_room = 2;                            // m more while the team is set to press (INF)
  float stuck_to = 1.2f;                              // m
  float ball_far_upfield = 15;                        // m beyond his man
  float fast_ramp = 10, fast_room_more = 2, fast_room_least = 1;  // for a fast man making for goal: 1 to 3 m
  int slower_by = 20;                                 // points of speed the marker is slower at which he keeps off fully
  float slower_room = 2;                              // m
  float free_kick_near = 14, free_kick_wide = 10, free_kick_room = 1.8f;  // m: at a free kick near our box, the room at the most
  float taker_seconds = 0.8f, taker_room = 1.5f;      // s and m: more while a man by the ball is in his run-up (INF)

  // A man in a line does not drop behind it.
  float line_pressed = 3, line_just_won = 2;          // s since the ball changed over which the line is pushed
  float won_ball_depth = 10, won_depth_less = 20;     // m
  int attack_level_high = 3;
  float past_his_man = 5;                             // m
  float step_past = 2;                                // m goal side of his man where he may drop
  float margin_from = 4, margin_full = 8;             // m the ball is beyond the second number of the back line (INF)
  float line_near_place = 8;                          // m across from his place in the formation
  int middle_line = 2;

  // The man a restart goes to, out wide: he is taken from this place.
  float restart_ahead = 3, restart_wide = 3.5f;        // m toward their goal of him, and at the most this far beside our box

  // The blend.
  float run_across_share = 0.8f;                      // of his run across that the blend across is given

  // The limits.
  float past_goal_line = 0.62f;                       // m he may stand behind the goal line, and inside the touch line
  float keeper_room = 6;                              // m off our keeper in his area
};
inline constexpr Numbers kPes;

}  // namespace pes::mark_place
