// The numbers of the defenders' reach tests, as PES has them.
#pragma once
#include <cstdint>

namespace pes::defender_reach {

struct Numbers {
  // Whether the slide gets to the ball first (0x140973000). "Daring" is the caller's argument.
  float own_near_m = 18.0f;             // his own record's distance has to be above this (OPEN: to what)
  float team_mate_soonest_s = 1.5f;     // nobody else of the side (0x140A4EE40) may be there this soon
  float ball_height_m = 0.6000000238418579f;
  float carrier_soonest_s = 1.0f;       // daring under 2: not when the carrier needs longer than this
  float daring_full = 3.0f;
  float ball_fast_kmh = 35.0f, kmh_per_ms = 3.5999999046325684f, carrier_part = 0.5f, carrier_base_s = 1.5f;
  float carrier_turned_deg = 60.0f;
  int8_t move_kind_never = 87;          // OPEN
  float times_apart_per_daring = 0.5f, times_apart_s = 1.0f;  // his time and the carrier's to their own feet differ by no more
  float reach_deg = 120.0f;             // daring under 3
  // Whether a slide from here catches the carrier (0x14096F9A0).
  float limit_handed = 0.6944444179534912f;  // over the frame rate, to 0x140458740 and 0x140A6C6D0; OPEN
  float his_back_deg = 92.0f, runs_straight_deg = 10.0f, faces_alike_deg = 90.0f;
  float speed_low = 22.5f, speed_high = 32.70000076293945f;  // both through 0x14043C430
  float angle_span_deg = 90.0f, angle_base_deg = 90.0f;
  float ahead_m = 2.5f;                 // where he is taken to be
  float side_from_deg = 110.0f, side_to_deg = 150.0f, side_span_deg = 40.0f;
  float reach_by_side_m = 0.4000000059604645f, reach_base_m = 0.6499999761581421f, reach_added_m = 2.5f;
  // Whether somebody meets the ball (0x140A53690).
  uint32_t frames_seen = 247;           // asked for 2 to 249 frames ahead
  int height_of_the_one = 5, height_of_the_others = 6;  // OPEN: the heights 0x140A4EB80 answers by these
  float road_more_m2 = 4.0f, higher_m = 0.10000000149011612f;
};
inline constexpr Numbers kPes{};

// A man's record of places (0x140A489F0): which of the two by 0x140A58320.
inline constexpr uint64_t kPlaceWhenFour = 0x1414, kPlaceElse = 0x1420;

}  // namespace pes::defender_reach
