// The numbers of the chance run's searches. Each is PES's, read from its program; lengths in metres, angles in degrees.
#pragma once
#include <cstdint>

namespace pes::chance_way {

struct Numbers {
  float wing_short_of_goal_line_m = 12.0f;  // the search beside the line stops with the ball nearer the goal line than this
  float wing_ball_ahead_of_halfway_m = 10.0f;  // the margin of PES's own test of how far the ball is (0x140A4C720)
  float wing_ball_across_max_m = 12.0f;        // from the man to the ball, across
  float wing_ball_across_min_m = 2.0f;
  float wing_ball_across_own_side_m = 7.5f;    // with the ball wide and the man not outside it
  float facing_away_max_deg = 45.0f;           // the ball off the way his team faces
  float wide_man_facing_min_deg = 25.0f;       // a man out wide needs the ball at least this far off that way
  float line_depth_max_m = 20.0f;              // from the ball to the defenders' line, along the pitch
  float opponent_speed_near_mps = 18.055557f;  // 65 km/h: how fast the first look at an opponent's way lets him be
  float opponent_speed_far_mps = 19.444445f;   // 70 km/h: the same for each place
  float probe_toward_m = 7.0f;                 // lanes are tried from 7 m one side of the ball to 7 m the other
  float heading_speed = 0.6944444f;            // 2.5 km/h in m/s: below it his heading is not his way (INF)
  float running_speed_of = 22.5f;              // km/h, turned into m/s by PES (0x14043C430)
  float running_share = 0.8f;                  // of it: above that he counts as running
  float running_heading_max_deg = 100.0f;      // off the way his team faces
  float turn_away_min_deg = 45.0f;             // the way to the place off the way his team faces
  float running_turn_max_deg = 75.0f;          // a running man does not turn further than this
  float place_across_min_m = 7.5f;             // the place from the man, across
  int32_t lane_value_min = 50;                 // the team's value of the lane for him (+0xBAB4, OPEN)
  float blocked_extra_m = 5.5f;                // beyond the place, for the look along his way (0x140A4FEA0)
  float blocked_kmh = 50.0f;                   // the same look (INF)
  float free_place_angle_deg = 360.0f;         // 0x140A53DA0: all round
  float free_place_m = 7.5f;                   // its radius, and that of 0x140A4F720
  float nearest_slack_m = 2.0f;                // no opponent nearer the place than the man's distance less this
  float clear_line_m2 = 12.25f;                // an opponent 3.5 m off the ball's way: a clear line above it

  // The search beside a defender (0x140673AD0).
  float gap_ball_ahead_margin_m = 2.0f;        // of PES's test of the ball against the man (0x140A4C720)
  float gap_ball_across_min_m = 8.0f;          // from the man to the ball, across
  float gap_marked_ball_near_m2 = 144.0f;      // 12 m, when 0x140A4F1E0 says yes (OPEN what it asks)
  float holder_moving_kmh_of = 32.7f;          // 100 over this many ticks' worth: the holder counts as moving (INF)
  float holder_lead_m = 2.5f;                  // a moving holder's ball is taken this far along his heading
  float line_ahead_margin_m = -10.0f;          // the defenders' line against the man: the search starts at all
  float line_near_margin_m = -6.0f;            // and: close enough that a man out wide needs no further test
  float wide_man_angle_deg = 70.0f;            // 0x140A4E720 for a man out wide
  float wide_man_reach = 30.0f;                // the same (OPEN)
  float defender_by_line_margin_m = -5.0f;     // an opponent counts only this near the defenders' line
  float defender_across_max_m = 500.0f;        // from the ball: one on each side must exist
  float defenders_apart_min_m = 6.0f;          // the two beside the ball, across
  float defender_to_man_max_m2 = 49.0f;        // 7 m from the man to the nearer of the two
  float between_across_min_m = 1.0f;           // a third opponent this far off him, between him and the man, ends the search
  float lane_off_defender_min_m = 1.0f;        // lanes tried: this far to this far across from the defender
  float lane_off_defender_max_m = 3.0f;
  float gap_turn_away_min_deg = 42.0f;         // the way to the place off the way the team faces
  float pass_along_m = 100.0f;                 // how far the lines of the man's way and the ball's are drawn
  float sweep_heading_max_deg = 65.0f;         // a ball direction off the holder's heading
  float sweep_step_deg = 3.0f;                 // from the team's way toward the defender
  float sweep_stops_short_deg = 1.0f;
  float meet_past_line_m = 12.0f;              // of the ball's meeting with the man's way, against the defenders' line
  float meet_by_goal_line_m = -3.0f;           // and against the goal line
  float meet_to_ball_max_m2 = 196.0f;          // 14 m, unless 0x140A50250 answers above 0 (OPEN)
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::chance_way
