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
  float near_goal_from = 20;                          // m: the room shrinks from so far past halfway to so far in front of our box line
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

  // The blend along the pitch (0x140625E00): how far beyond his formation place he may be drawn.
  float reach_ball_near = 25, reach_ball_far = 50;    // m the ball is beyond the back line: over which the reach grows
  float reach_upfield = 4;                            // m for a man of no special role
  float turned_little = 20, turned_much = 50;         // degrees the way to his man is turned from our goal: a centre back
  float centre_ball_near = 10, centre_ball_far = 15, centre_pressing = 1.5f;  // m; the last is the least, and the reach while pressing
  float centre_man_near = 10, centre_man_far = 15;    // m from his man: a centre back close to him takes all of it
  float full_turned_little = 40, full_turned_much = 90;  // degrees: a full back
  float full_man_near = 2, full_man_far = 5, full_base = 2, full_pressing = 3, wide_reach = 6;  // m
  float most_reach = 10, tight_reach = 5;             // m, the second under the mark-tight instruction
  float opposite_reach = 15;                          // m while the other side has a man at his place of the sheet (INF)
  float press_ball_ahead = 2;                         // m the ball is past him
  float press_near = 20, press_far = 35, press_push = 20;  // m: pressing draws him up by up to the last
  int all_out_level = 4;                              // attack level at which pressing is full at once
  float all_out_near = 10, all_out_far = 30;          // m
  float keen_from = 2, keen_full = 4;                 // attack levels over which an attacking side leaves men higher
  float full_back_up = 6;                             // m
  float least_room = 3, full_back_room = 6, special_full_more = 2;  // m: centre back, full back
  float special_centre_more = 1;                      // m
  float man_reach = 30, own_line_reach = 10;          // m under the instructions
  float throw_in_behind = 28, throw_in_back = 3, throw_in_other = 10;  // m
  float behind_ball = 4, ball_margin = 2, goal_side_of_ball = 5, back_behind_ball = 8;  // m
  float told_near = 5, told_far = 15, told_span = 10, told_line_near = 3, told_back = 3;  // m: a man stuck to is followed toward the ball
  float held_near = 20, held_far = 40, held_line_near = 10;  // m: the same for the man singled out
  float wide_margin = 2;                              // m inside the box's side
  float behind_limit = 5;                             // m toward their goal of halfway a centre back goes at the most
  float ahead_of_human = 8, settled_ahead = 3, under_ball = 7;  // m: a man of the last line off the ball; the first when a human plays his man
  float kick_out = 5, kick_line = 18;                 // m at a goal kick

  // The blend across the pitch (0x1406276B0).
  float look_across_ahead = 0.1f;                     // s: where his man will be for it
  float across_least = 2, across_special = 4;         // m he may step across: anybody, and for the man singled out
  float ball_out_of_box = 5, ball_well_out = 13;      // m beyond our box line, over which the ball counts as upfield
  float ball_near = 45, ball_far_off = 55;            // m from his man
  float line_near = 15, line_far = 30, tight_line_near = 5;  // m the ball is beyond our line; the last under mark-tight
  float wide_margin_by_line = 5;                      // m inside the box's side from which his man counts as wide
  float told_room = 3, told_room_share = 4;           // m, times this: under the mark-this-man instruction
  float danger_room = 12;                             // m more at the most in danger, the ball far from our line
  float cover_near = 2, cover_far = 5, cover_room = 6;  // m: our last man, by how far the next one is from him
  float deep_margin = 2;                              // m beyond our box line
  float wide_ball_room = 5;                           // m, the ball wide of the goal area
  float beyond_from = 6, beyond_full = 10;            // m his man is beyond him: the room goes back to the least
  float restart_room = 30;                            // m for the man a restart goes to
  float level_near = 5, level_far = 10;               // m his man is beyond him over which he stops following across
  float moved_from = 2, moved_full = 5;               // m the place across differs from where he was sent
  float ball_upfield = 30;                            // m beyond our box line, where `drop_goal_side` is full
  float drop_goal_side = 6;                           // m
  float across_ability_low = 50, across_ability_high = 75, across_weak_share = 0.25f;  // a weak man follows a quarter less
  float away_from = 4, away_full = 10, away_drop = 3;  // m, in danger

  // The rate (0x1406216A0): of 100, how far he follows out of the formation.
  float rate_box_margin = 8, rate_deep_mark_share = 0.5f;  // m; share under a flag of the side (OPEN)
  float rate_turned_out = 30, rate_cross_depth = 15;  // degrees off their heading; m beyond our box line
  float rate_facing_him = 80, rate_facing_away = 160;  // degrees the crosser is turned from the man
  float rate_ball_close = 8, rate_ball_far = 15;      // m the ball from the man
  float rate_line_from = -2, rate_line_end = 3, rate_line_gone = 7;  // m the man is beyond our line
  float rate_near_ball = 10, rate_far_ball = 30;      // m
  float rate_coming_end = 6, rate_coming_gone = 8, rate_coming_near = 30, rate_coming_far = 40;  // m, the ball about to be played
  float rate_ability_base = 60, rate_by_ability = 40;  // of 100 of the way up: the base, and what an ability of 100 adds (OPEN which)
  uint32_t rate_first_seconds = 5;                    // s of the match's clock
  float rate_facing_place = 50;                       // at the least for the man at his place of the sheet
  float rate_keen_from = 2, rate_keen_full = 4, rate_keen_stopped = 3;  // attack levels
  float rate_tight_end = 15, rate_tight_gone = 17;    // m beyond our line, under mark-tight
  float rate_corner_near = 18, rate_corner_far = 35;  // m
  float rate_humans_man = 80;                         // at the least
  float rate_free_kick_near = 10, rate_free_kick_far = 20, rate_place_beyond = 8;  // m behind our box line; m
  float rate_throw_deep = 2, rate_throw_shallow = 13, rate_throw_near = 12, rate_throw_far = 16;  // m

  // The depth the formation lets him have (0x140622A80).
  float depth_ahead = 0.1f;                           // s: where the men are taken to be
  float depth_drop = 4, depth_told_drop = 5;          // m below the team's line; none at a free kick; more under three instructions
  float depth_carrier_room = 5;                       // m short of our line from which the man on the ball counts
  float depth_near_squared = 36, depth_cone = 60;     // m2 and degrees: nobody of theirs this near him and this far round their way
  float depth_behind_ball = 5;                        // m
  float depth_human_throw = 8, depth_own_line = 6, depth_own_line_coming = 9, depth_own_line_deep = 12;  // m back
  float depth_coming = 5, depth_coming_deep = 8, depth_tight_more = 2;  // m back, the ball about to be played
  float depth_ball_near = 15, depth_ball_far = 30;    // m the ball is beyond the last line
  float depth_wide_margin = 5;                        // m
  float depth_box_near = 10;                          // m beyond our box line

  // A corner their man takes himself (0x1406228E0).
  float corner_near_ahead = 1.5f, corner_near_wide = 3;  // m from the ball toward their goal; outside the box's side
  float corner_taken_within = 3.0f;
  float corner_far_ahead = 6, corner_far_inside = 9;  // m; inside the touch line, if 0x140A4F720 says so (OPEN)

  // The limits.
  float past_goal_line = 0.62f;                       // m he may stand behind the goal line, and inside the touch line
  float keeper_room = 6;                              // m off our keeper in his area
};
inline constexpr Numbers kPes;

}  // namespace pes::mark_place
