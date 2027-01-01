// The numbers of the rules in this folder, as PES has them. Distances in metres, angles in degrees.
#pragma once

namespace pes::stop_second {

struct Numbers {
  // Running beside the man on the ball (0x140694D10).
  float beside_most_ahead_m = 8.0f;       // along the pitch, between the two
  float beside_least_deg = 60.0f;         // the bearing from the man on the ball to him, off the way his side attacks
  float beside_most_deg = 120.0f;
  float beside_cone_deg = 70.0f;          // nobody of the other side in this cone from the man on the ball towards his side
  float beside_cone_m = 7.0f;
  float beside_near_across_m = 20.0f;     // closer than this across the pitch he counts even off side
  float beside_offside_m = -6.0f;

  // The ball turned away behind him (0x14068DBA0).
  float behind_offside_m = -3.0f;
  float behind_least_away2_m2 = 100.0f;   // squared distance from him to the ball
  float behind_past_m = 5.0f;             // he is this far past the ball along the pitch
  float behind_gone_deg = 135.0f;         // turned this far from him: over whatever the rest says
  float behind_turned_deg = 120.0f;       // turned this far from him: over, unless he plays forward at a man ahead of him
  float behind_forward_deg = 90.0f;       // how far off the attack's way still counts as forward
  float behind_ahead_of_ball_deg = 36.0f; // the bearing ball to him, off the attack's way

  // The man on the ball turns back (0x14068E300).
  float back_offside_m = -6.0f;
  float back_age_s = 0.1f;                // he has carried his order this long
  float back_turned_deg = 25.0f;          // course, kick and body all this close to "back across, away from his side"
  float back_least_place_m2 = 144.0f;     // squared: the man on the ball to his adjusted place
  float back_least_apart_m2 = 25.0f;      // squared: the two men (PES compares with the same 25 as the angle)
  float back_not_facing_deg = 105.0f;     // the man on the ball faces this far from the place: over

  // The man on the ball is free to play him (0x1405A4F40).
  float free_offside_m = -8.0f;
  float free_ball_line_m = -12.0f;        // the ball against the other side's offside line
  float free_near_line_m = -8.0f;
  float free_close_cone_deg = 180.0f, free_close_m = 7.5f;    // three cones from him towards the goal, all empty
  float free_mid_cone_deg = 145.0f, free_mid_m = 10.0f;
  float free_far_cone_deg = 120.0f, free_far_m = 100.0f;
  float free_short_of_box_m = 8.5f;       // he is no nearer the goal line than this much before the box line
  float free_most_place2_m2 = 1764.0f;    // squared: the ball to the place
  float free_most_turned_deg = 155.0f;    // the man on the ball's body off the place
  int free_last_forward_rank = 3;         // one of the four furthest forward

  // They go different ways (0x14068DE30).
  float ways_least_away2_m2 = 144.0f;     // squared: the two men
  float ways_most_off_side_deg = 65.0f;   // his place off straight across, and the other's course and kick off the other way
  float ways_past_m = 3.0f;               // he is this far past the man on the ball along the pitch
  float ways_offside_m = -4.0f;
  float ways_least_him_off_deg = 85.0f;   // the bearing to him off the other way
  float ways_not_facing_deg = 95.0f;      // the man on the ball's body off the place

  // A cross is on its way (0x1405A4B90).
  float cross_inside_box_line_m = 5.0f;  // the ball or man is no nearer the end than this much inside the box line
  int cross_age_s = 2;                   // the pass is no older
  float cross_least_flown2_m2 = 49.0f;   // squared
  float cross_goal_deg = 50.0f;          // the goal off the line of the ball's way

  // The pass would be cut out (0x1405A1CC0).
  float cut_most_apart2_m2 = 16.0f;    // squared: asked only of men this close to the man on the ball
  float cut_ahead_m = 10.0f;           // the line from him towards where his motion takes him
  float cut_least_speed_kmh = 4.0f;
  float cut_reach_from_kmh = 32.7f, cut_reach_to_kmh = 12.9f, cut_reach_to_share = 0.8f;
  float cut_reach_least_m = 2.5f, cut_reach_more_m = 6.0f;  // how far from him a meeting counts, by his speed
  float cut_unused_kmh = 22.5f;
  float cut_spare_s = 0.2f;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::stop_second
