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
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::chance_way
