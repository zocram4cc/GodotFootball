// The numbers of the searches of the second-line run for particular cases. Each is the program's own (0x14060F9F0 and its siblings).
#pragma once

namespace pes::second_line_search {

struct Numbers {
  // The set-up search (0x14060F9F0).
  float set_up_short_of_end_m = 5.0f;     // no farther forward than this short of the goal line
  float set_up_offside_slack_m = -2.0f;   // of the test against their line
  float set_up_near_ball_m2 = 225.0f;     // squared metres: nearer the ball than this he needs not be ahead of it
  float set_up_across_ball_m = 18.0f;     // farther from the ball: at most this far across from it
  float set_up_along_ball_m = 15.0f;      // farther from the ball: at most this far ahead of it
  float set_up_beside_ball_m = 4.0f;      // where he is wanted: on the halfway line, this far across from the ball, on his side of it
  int set_up_role_always = 7;             // roles from this number on need no playing style
  int set_up_role_held_first = 3;         // when 0x140611C20 answers yes, roles 3 and 4 stay
  int set_up_role_held_last = 4;

  // The wide search (0x1406121E0).
  float wide_ball_from_touchline_m = 10.0f;  // the ball at most this far inside the touchline
  float wide_ball_past_halfway_m = 14.0f;    // and at least this far into their half
  float wide_man_inside_lane_m = 10.0f;      // he must be out beyond the inside lane less this
  float wide_man_short_of_end_m = 3.0f;      // and no farther forward than this short of the goal line
  float wide_other_side_m = 3.0f;            // across the pitch from the ball: at most this far beyond the middle
  float wide_wanted_inside_lane_m = 3.0f;    // where he is wanted: this far inside the lane, on the side of the ball

  // The search while a pass of ours is played across (0x140610A30).
  float across_after_the_kick_s = 0.15f;      // not before this long after the kick
  float across_least_off_heading_deg = 55.0f; // the ball lies off the side's heading, seen from where it was played to, by at least this
  float across_most_off_heading_deg = 125.0f; // and at most this
  float across_most_to_target_m2 = 484.0f;    // squared metres from the ball to where it was played
  float across_nearest_across_ball_m = 7.5f;  // his z differs from the ball's by at least this
  float across_farthest_across_ball_m = 30.0f;// and at most this
  float across_most_along_ball_m = 13.0f;     // his x differs from the ball's by at most this
  float across_from_end_m = 18.0f;            // he is at most this far short of the goal line
  float across_ball_slack_m = 12.0f;          // of the test against the ball
  float across_not_slack_m = -5.0f;           // 0x140A4C9A0 must answer no with this
  float across_yet_slack_m = -15.0f;          // and yes with this
  float across_off_goal_deg = 15.0f;          // 0x140439F90 for him differs from the heading by at least this
  float across_off_own_line_m = 7.0f;         // his x differs from the analysis' line (+0x38) by at least this
  int across_least_role = 3;                  // roles below stay
  int across_role_held_last = 4;              // when 0x140611C20 answers yes, roles up to this stay too

  // The search beyond the man on the ball (0x140611140).
  float beyond_highest_ball_m = 1.0f;          // the ball no higher than this
  float beyond_ball_slack_m = 8.5f;            // of the test against the ball
  float beyond_behind_slack_m = -12.0f;        // 0x140A4C9A0 must answer no with this
  float beyond_farthest_from_carrier_m2 = 1764.0f; // 0x14044E020 of him and the carrier at most this
  float beyond_carrier_turned_deg = 90.0f;     // the carrier faces this far off the side's heading ...
  float beyond_off_his_facing_deg = 45.0f;     // ... then a man this far off his facing must not be past the ball
  float beyond_carrier_away_deg = 100.0f;      // the carrier faces, or 0x1404AB8E0 points, this far off the heading ...
  float beyond_carrier_close_m2 = 256.0f;      // ... then a man nearer than this ...
  float beyond_level_with_ball_m = 4.5f;       // ... and this level with the ball stays
  float beyond_mate_behind_slack_m = -3.5f;    // a mate counts only if 0x140A4C9A0 answers no with this
  float beyond_mate_along_m = 10.0f;           // and he takes the man's place within this along
  float beyond_mate_across_m = 8.0f;           // and this across
  int beyond_least_role = 3;
  int beyond_roles_that_stay[2] = {5, 8};
  int beyond_most_refused = 3;                 // after this many men 0x14060D960 found no spot for, the search ends
};

}  // namespace pes::second_line_search
