// The numbers of the two searches, each PES's own (read from the program).
#pragma once
#include <cstdint>

namespace pes::chance_worth {

// The run in behind for a pass (0x14059DC20).
struct RunInNumbers {
  float short_of_box_m = 15.0f;      // he must be no further short of the box's front than this
  float past_box_m = 2.0f;           // and no further past it
  float wide_inside_box_m = 5.0f;    // further inside the box's sides than this, he is "central"
  float central_ball_across_m = 12.0f;  // a central man needs the ball this far to the side of him
  float asked_behind_m = -6.5f;      // 0x140A4C9A0 with this (OPEN what it measures)
  float deep_enough_m = 8.5f;        // short of the box's front
  float ball_along_m = 15.0f;
  float ball_across_m = 30.0f;
  float ball_deeper_m = 3.0f;
  float ball_reach_sq_m2 = 900.0f;
  float marker_across_m = 10.0f;     // the marker is this near across
  float level_with_marker_m = 1.0f;
  float marker_open_deg = 90.0f;     // within this of the side's heading, the marker's movement is looked at
  float marker_pace = 15.0f;         // OPEN the unit (0x1404C8DC0 converts it)
  float marker_turned_deg = 55.0f;
  float step_m_s = 0.69444442f;      // 2.5 km/h
  float beyond_line_m = 5.0f;        // the places: this far past the offside line
  float at_most_ahead_m = 8.5f;      // or this far ahead of him, when the first is further away
  float rows_apart_m = 4.0f;
  float places_apart_m = 3.5f;
  int rows = 3, places_a_row = 3;
  float not_at_marker_deg = 5.0f;    // a place in line with the marker is passed over
  float off_heading_deg = 32.0f;     // and one nearly straight ahead
  float turn_deg = 135.0f;           // from where he faces
  float passer_turn_deg = 90.0f;     // from where the man with the ball faces
  float ray_m = 200.0f;
  float short_pass_m = 14.0f;        // further only when 0x140A50250 counts somebody
  int opponents_looked_at = 3;       // by angle off the ball
  float opponent_reach_deg = 60.0f, opponent_reach_m = 20.0f;
  float late_share = 1.1f;           // the ball's time to the opponent's spot, a tenth more
  float near_goal_m = 15.0f, far_goal_m = 60.0f;
  float worth_of_each = 100.0f;      // of nearness to goal, of being first there, of an opponent's lead
  float race_lost_s = 0.4f;          // he this much later than the marker: nothing for being first
  float race_won_s = -0.2f;          // this much earlier: all of it
  float lead_none_s = -0.5f;
};
inline constexpr RunInNumbers kRunIn{};

struct Numbers {
  // The place on the offside line (0x14059ED10).
  uint8_t certain = 100;             // the worth of a lane one of the ways in says yes to
  int last_lane = 32;                // the pitch's width is cut into lanes 0 to 32
  float kept_off_mate_m = 6.0f;      // across, from where the named team-mate is going
  float called_across_m = 7.0f;      // across, from the place the team has noted (OPEN what it is)
  float facing_within_deg = 45.0f;   // of where he faces, when the caller asks for it
  float nearest_start_m = 100.0f;    // a lane worth nothing must be nearer than this to be picked

  // The one man who goes (0x140603D00).
  int state_at_least = 4;            // of his state in the team (OPEN)
  float wide_of_box_m = 2.0f;        // he may stand this far outside the box's sides
  float short_of_box_m = 5.0f;       // and must be at least this far short of its front
  float ball_past_box_m = 5.5f;      // a ball this far inside the box must be near the middle
  float ball_from_him_across_m = 17.0f;
  float ahead_of_ball_m = -2.5f;     // "deeper by more than this": he must be 2.5 m further forward than the ball and the carrier
  float check_angle_beyond_m = 10.0f;  // this far from the ball across, he must also face away from it
  float facing_off_ball_deg = 110.0f;
  float reach_sq_m2 = 625.0f;        // 25 m to the ball, squared
  float reach_asked_sq_m2 = 1024.0f;  // 32 m, when the passer's side asks for him
  float same_lane_m = 8.0f;          // across: another runner this close and further forward is enough
  float further_than_ball_m = -3.0f;  // that runner counts unless the ball is this much deeper than him
  int most_past_ball = 2;            // team-mates past the ball
  float past_box_front_m = 1.5f;     // a team-mate counts as waiting in the box from this far past its front
  float waiting_across_m = 15.0f;    // and this near the middle
  int most_in_box = 2;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::chance_worth
