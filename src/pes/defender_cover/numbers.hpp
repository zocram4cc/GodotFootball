// The numbers PES 2021 decides with who covers the man at the carrier, and where (0x1406315B0 and what only it calls). Metres and degrees; a team's
// own frame: x from the halfway line toward the goal it attacks, z across.
#pragma once
#include <cstddef>
#include <cstdint>

#include "../bands.hpp"

namespace pes::defender_cover {

// What a team's knowledge of this is: dt18's constant_team.bin, object defenceCover.o (PES's table 0xBB). Read at run time, so a patch changes
// them: docs/atlas/defenceCover.md says what each does and what value is installed.
struct Settings {
  uint8_t unknown_00[0x0C];
  float adjust_angle_rate, adjust_correct_dist, adjust_dist_delay;
  float unused_18;
  float adjust_z, adjust_z_rate;
  float unused_24, unused_28;
  float base_angle_cut_side0, base_angle_cut_side1;
  float unused_34;
  float check_dist_base_to_cover, check_dist_trans_to_cover;
  float correct_adjust_angle, correct_angle_width0, correct_angle_width1, correct_dist0, correct_dist1;
  float cover_adjust_angle, cover_adjust_dist, cover_angle, cover_df_angle, cover_df_angle2, cover_dist;
  float unused_6c;
  float diff_continue_target_line_x, diff_target_line_x;
  uint32_t unused_78;
  uint8_t is_near_player_assign, unused_7d[3];
  float limit_dist_x_mf_line, mf_limit_rate, min_cover_dist;
};
static_assert(offsetof(Settings, adjust_z) == 0x1C && offsetof(Settings, base_angle_cut_side0) == 0x2C && offsetof(Settings, check_dist_base_to_cover) == 0x38 &&
              offsetof(Settings, cover_adjust_angle) == 0x54 && offsetof(Settings, cover_dist) == 0x68 && offsetof(Settings, diff_continue_target_line_x) == 0x70 &&
              offsetof(Settings, is_near_player_assign) == 0x7C && offsetof(Settings, min_cover_dist) == 0x88);
inline constexpr int kCoverTable = 0xBB;
inline constexpr int kChangeTable = 0xBA;             // defence.o, of which only maxWaitTime is read
inline constexpr uint64_t kMaxWaitTime = 0x8C;        // steps of this pass (docs/atlas/defence.md)

// The rest is written in the program.

// With more men than this on the pitch in the back line, the one on the ball's side is let be: he need not give ground, keep the middle
// or keep within the box's width.
inline constexpr int kBackThree = 3;

// Until when the team covers at all (0x140632210, 0x14062ACF0, 0x14062ADE0).
struct When {
  float carrier_near_the_covered = 25;  // the man covered must be so near the ball
  float line_hysteresis = 1;            // once covering, the line is so much nearer our goal
  int settled_seconds = 7;              // after a kick-off the line below is the goal line; later the coach's Defensive Line
  float slider_steps = 10;
  float frontline_low = 20, all_out_low = -8, all_out_high = 22;  // the line from slider 0 to 10; Frontline Pressure ends at the goal line
  // metres added by the attack level: -1 all behind, 0, 1, 2 (none), 3, 4 all forward
  float level0 = -40, level1 = -30, level3 = 20, level4 = 30;
};

// Which line's place the cover takes (0x14062D350).
struct Line {
  float midfielder_upfield = 2;  // the second midfielder, so far the wrong side of the ball, sends the cover to the back line
  float ball_near_the_back = 5, first_time_adds = 2;
  float forward_line_needs_seed = 3;  // a forward line's cover needs a seed so far into their half
};

// Is the first man well placed (0x140630150).
struct Placed {
  Band ball_upfield_of_the_back{0, 12};  // the sectors narrow by correctAdjustAngle as the ball comes to the back line
  Band ball_to_the_side{20, 45};         // degrees off straight back: the reach grows by adjustCorrectDist, and a second sector turns to the flank
  float to_the_flank_left = 180, to_the_flank_right = 0;  // for the ball at z > 0, else
  float run_seconds_after_a_change = 0.15f;  // his run is followed so much farther if he was well placed before
  float aim_ahead = 3.5f;                    // how far before the receiver he heads
  float seconds_per_100_m = 12.9f;           // how fast he gets there
  int motion_overtaken = 0x14;
};

// The point the places are measured from (0x14062EF30).
struct Seed {
  float carrier_ahead_seconds = 0.8f;
  Band carrier_from_our_goal{20, 30};  // nearer, the seed is the carrier a moment ahead; farther, the covered man's side or depth comes in
};

// The two places (0x140631DE0, 0x14062F2B0, 0x14062EDC0, 0x14062D790, 0x14062FE40).
struct Places {
  float walking = 0.6944444f;                         // m/s: how PES smooths a man's run
  float runs_across_from = 32.7f, runs_across_to = 22.5f;  // seconds per 100 m
  float behind_the_touchline = 2;                     // inside the touchline by so much
  float below_the_seed = 3, between_the_lines = 65;   // percent: a midfield cover never behind this much of the way from the midfield to the back
  float flank_man_deeper = -5;                        // the place outside the flank man of the covered midfield line
  float high_ball_adds = 3;
  float straight_back = 270;                          // degrees
  Band own_area{-10, 2};                              // about the box's line: how far "back" turns to the goal
  Band wide{10, 5};                                   // |z| from, to half width less this: coverAdjustAngle
  float goal_front_half_width_adds = 5;               // the ball so near the middle
  float next_man_near_squared = 25;                   // m2: or the man next at it within 5 m
  int after_kick_off_seconds = 6;
  Band beaten{40, 75};                                // degrees between the first man's bearing and coverDfAngle2: how far the man side opens
  Band far_out{1, 11};                                // of f: metres in front of the own area's line
  Band out_wide{5, 0};                                // from, to the box's half width
  float corner_margin = 6;
  int corner_areas = 0x0C;
  float low_ball = 1.5f, ball_is_up = 2;              // a high ball
  float toward_our_goal = 75;                         // degrees
  float high_ball_floor = -9;                         // the floor of a back-line cover drops against it
  float floor_before_the_ball = 8, floor_drops_most = 6;
  float lines_apart = 3.5f;
  float behind_goal_area = 1;                         // never deeper than so far behind the goal area's line
};

// The man inside when the ball is wide (0x14062C5A0).
struct Inner {
  Band ball_wide{14, 17};
  float man_at_his_place = 7, man_off_his_place = 15, off_slope = -0.125f;
  Band body_behind{90, 110};                          // degrees off straight back
  float place_beside = 90;
  float beaten_from = 0.5f;                            // of the two weights' product
  float beaten_left = 200, beaten_right = 340;        // degrees, in place of baseAngleCutSide0/1
  float near_the_area = 7;                             // of the ball's depth from the own box's line
};

// The places that stay open (0x14062F8C0).
struct Open {
  float sector = 55, closed_narrower = 5;              // degrees of the goal's view; a place that was closed needs this much less to open
  float near_his_place = 4, near_margin = 1.2f;
  float running_back = 75;                             // degrees of straight back
  float point_near_his_place = 2.7f;
};

// The four last corrections of a place (0x14062CCF0, 0x140631160, 0x140631420, 0x14062D150).
struct Correct {
  float back_to_the_line = 0.8f;                       // of the way a back-line cover keeps in front of the line
  Band deep{-3, 5};                                    // m from the own box's line: the ball
  float own_width_most = 15, flank_width_most = 8;
  Band ball_deep{6, 16};                               // m beyond the own box's line
  Band man_behind_ball{6.5f, 14};
  Band ball_upfield{-2, 8};                            // m from the own box's line
};

// Who takes a place (0x140631CB0, 0x14062E240, 0x14062D9A0 and their vetoes).
struct Who {
  float search_start = 200;                            // no man with a greater distance is taken
  float nearest_start = 10000;                         // m2
  float already_covers = 2, favoured_adds = 4;         // bonuses
  float forward_near = 5;                              // a forward may come to a midfield place so near to its own
  float beside_covered = 4, swap_needs = 5;            // m: the partner of the covered man
  float close_to_point = 7, close_bonus = -5;
  float head_start_divisor = 6, arrive_divisor = 3;    // of a second's frames: who is at the point before the ball
  float seconds_per_100_m = 12.9f;
  float facing = 90, facing_reach_else = 2;            // m
  float goal_side_penalty = 5, standing_penalty = 15;
  float fallback_covering = -0.7f, fallback_behind_seed = -1.5f;
  float wide_in_the_box = 1.44f, off_the_goal_line = 130, off_penalty = 8;
  float closer_place_margin = 3, place_wins = 2.5f;
  float ahead_of_his_place = 90, ahead_covering = 5;   // degrees: a back-line man on a midfield place
  // vetoes
  float wide_seed = 10, already_covering_adds = 2;     // from the touchline
  float upfield_of_box = 5, box_margin = 2, covering_margin = 1.2f, point_past = -10;
  float line_depth_tackling = 7, line_depth = 5, ball_passed = -7;
  int tackling_action = 0x32;                          // what his body does, +0x5D0 (INF: the name)
  float wing_near_point = 12, wing_behind_back = 6, wing_facing_home = 65, wing_covering_point = 1.5f, wing_covering_angle = 4, wing_lateral = 8, wing_place_far = 10;
  float nearest_ball_upfield = 12, nearest_midfield = 7, nearest_cone = 70, nearest_range_adds = 5, nearest_box = 4;
  // the wait before a changed cover: maxWaitTime scaled from 1 at this fit to 0 at that
  Band fit{10, 50};
};

struct Numbers {
  When when;
  Line line;
  Placed placed;
  Seed seed;
  Places places;
  Inner inner;
  Open open;
  Correct correct;
  Who who;
};
inline constexpr Numbers kPes;

}  // namespace pes::defender_cover
