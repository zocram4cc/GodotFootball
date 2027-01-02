// The numbers of the searches, as PES has them. The pitch's own measures are read from the match (Lines, searches.hpp).
#pragma once
#include <cstdint>

namespace pes::run_searches {

struct Numbers {
  // IsCrossOn (0x140643A30)
  float cross_shape_turn_deg = 65.0f;        // a ball short of the box line: how far the side's heading may be from the straight attack
  float ball_deep_for_any_width_m = 10.0f;   // this far up the pitch the ordered width has grown to nothing
  float width_grows_from_box_share = 0.6f;   // ...and it starts to shrink at this share of the box line
  float width_floor_m = 8.0f;                // the widest the ball must at least be, at ball_deep_for_any_width_m
  float holder_cone_half_deg = 80.0f, holder_cone_m = 20.0f;  // of 0x140A4E3F0, along the attack's heading
  float holder_near_m = 3.5f;                // handed to 0x140A4E250: how near it counts the other side
  float lane_m = 6.0f;                       // the length handed to 0x140A72FB0
  uint8_t lane_kind = 12;
  float lane_wanted_pressed_m = 1.0f, lane_wanted_m = 0.8f;
  float short_of_box_m = 5.0f, short_of_box_by_concept_m = 15.0f;  // how far short of the box line the ball may be
  float beside_goal_area_m = 3.0f;

  // MenForTheCross (0x140642D00)
  int most_men = 4, some_men = 3, few_men = 2;
  float ball_up_for_most_m = 16.0f;
  float next_man_far_m = 49.0f;              // of 0x1404C8E60: squared, if it is a distance
  float ball_high_m = 1.5f;
  float heading_off_attack_deg = 90.0f, heading_off_inward_deg = 68.0f;
  float crowd_wide_m = 7.5f, crowd_near_m = 1.5f;
  float cone_half_deg = 240.0f, cone_m = 6.5f;

  // NoBetterPlacedMan (0x1406431E0)
  float level_with_the_ball_m = 12.0f;       // across the pitch
  float farther_than_found_m = 7.0f;
  float short_of_box_for_found_m = 5.0f, beside_goal_area_for_found_m = 5.0f, across_of_found_m = 10.0f, past_found_m = 6.0f;
  int role_left_out = 38;                    // OPEN

  // StaysBack (0x140645BA0)
  float ball_beyond_mark_m = 2.0f;           // the ball this far past the penalty mark: stay
  float deep_place_m = 100.0f;               // squared metres: the pass's end must be this far from the ball
  float pass_turned_off_deg = 65.0f;
  float ball_past_box_side_m = 4.0f;
  float ball_short_of_mark_m = 2.0f;
  float turned_away_deg = 130.0f;
  float running_kmh = 10.32f;                // of 0x14043C430
  float near_the_ball_m2 = 196.0f;

  // CrosserHasRoom (0x140643F50)
  float short_of_box_for_room_m = 6.0f, beside_box_m = 2.0f;
  struct Cone {
    float half_deg, length_m;
  } cones[4] = {{110.0f, 15.0f}, {165.0f, 5.5f}, {220.0f, 3.0f}, {265.0f, 2.2f}};
  float ball_at_feet_m2 = 25.0f;
  float facing_the_ball_deg = 40.0f;

  // MayGoForACross (0x1405A8290)
  float not_wide_of_m = 8.5f;                // of the point 0x140A76240 gives
  float too_far_across_m = 50.0f;
  float short_of_line_m = -8.0f, short_of_line_ordered_m = -18.0f;  // against the line of 0x140599D90
  float short_of_box_m_at_most = 14.0f;
  float near_across_m = 12.0f;
  float short_of_box_unordered_m = 5.0f;
  float aside_margin_m = -5.0f;              // handed to 0x140A4C9A0
  float beside_goal_area_counted_m = 2.0f, short_of_box_counted_m = 10.0f, past_counted_m = -14.0f;
  int crowd_of_mates = 2;
  float crowd_across_m = 16.0f, crowd_beside_goal_area_m = 4.0f, crowd_near_goal_m2 = 400.0f;
  float cone_to_him_deg = 60.0f, cone_to_him_m = 15.0f, cone_from_passer_deg = 70.0f, cone_from_passer_m = 5.0f;
  float short_of_box_for_passer_m = 6.0f;
  float reach_kmh = 22.5f, reach_seconds = 2.0f, reach_share = 0.8f;
  float target_up_the_line_m = 5.0f;
  float arrive_margin = 1.1f;
};

inline constexpr Numbers kStock{};

}  // namespace pes::run_searches
