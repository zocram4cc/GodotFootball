// The numbers of the defenders' reach tests, as PES has them.
#pragma once
#include <cstdint>

namespace pes::defender_reach {

struct Numbers {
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

}  // namespace pes::defender_reach
