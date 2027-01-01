// The numbers of the search for a chance run's spot, in PES's own values.
#pragma once
#include <cstdint>

namespace pes::chance_main {

struct Numbers {
  // How far ahead the runner is taken to be.
  float ahead_s = 0.3f;  // s, at the speed he has

  // The zones across the pitch that are looked at: numbers 0 to 32, a window round the zone of the place PES first thinks of.
  int last_zone = 32;
  int window_each_way = 8;   // zones to each side
  int window_wing_side = 10;  // zones, on the side of the ball's across-line, for a man asked for it (0x1405A0A70)
  float depth_past_him_m = 0.2f;  // when he is already level with the line the spots lie on, they go this far beyond him

  // A man who is running flat out and has been for long.
  float flat_out_m_per_hour = 3000.0f;
  float long_run_s = 0.1f;

  // Opponents standing where he would go. The spot is blocked when an opponent is nearer to it than the runner is, less a radius of his own.
  float opponent_radius_m = 7.0f;
  float opponent_radius_least = 0.6f, opponent_radius_more = 0.4f;  // share of the radius: behind him, and what facing adds
  float facing_full_deg = 55.0f;  // an opponent within this of the team's heading counts fully
  float facing_none_deg = 88.0f;  // from here on only the least share
  float facing_ramp_deg = 33.0f;

  // The other side of the ball, and clear of it across.
  float other_side_clear_m = 4.0f;  // beyond the pitch's own figure

  // Only for a spot with a wanted zone given.
  float wanted_zone_within_m = 10.0f;
  // After a long run, no turning back on himself beyond this.
  float no_turn_back_deg = 130.0f;

  // The score of a spot, out of 100.
  uint16_t full_score = 100;
  float near_the_named_spot_m = 7.0f;  // of the team's named place, across
  // A partner: further from the ball than the spot is, and the spot well off him.
  float partner_off_m = 2.0f, partner_full_m = 5.0f, partner_ramp_m = 3.0f, partner_bonus = 50.0f;
  // Which way to run from where he will be: forward and towards the goal's mouth.
  float bearing_near_heading_deg = 65.0f;
  float bearing_none_deg = 35.0f;  // from the best angle: no bonus
  float goal_mouth_margin_m = 1.5f;
  float bearing_bonus_share = 0.3f;  // of the score so far
  // Opponents near the straight line to the spot.
  float crowd_look_near_m = 20.0f, crowd_look_far_m = 40.0f, crowd_look_width = 12.0f;
  int crowd_near_penalty = -50, crowd_far_penalty = -25;
  int marker_on_line_penalty = -50;
  float marker_too_far_m = 225.0f;  // in the sorted list's own figure
  float marker_across_m = 3.0f, marker_turn_deg = 90.0f, marker_line_m2 = 1.0f;
  int wrong_side_penalty = 80, wrong_side_most = 90;
  // Far across, on the side away from the ball.
  float wide_from_m = 14.0f, wide_deep_from_m = 10.0f, wide_apart_from_m = 15.0f, wide_apart_full_m = 30.0f, wide_apart_ramp_m = 15.0f,
        wide_penalty = 50.0f;
  int shadowed_penalty = -50;

  // Between two spots of one score the one nearer along the pitch to the named place wins, or the nearer to what 0x1405973B0 measures.
  float near_enough_m = 5.0f;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::chance_main
