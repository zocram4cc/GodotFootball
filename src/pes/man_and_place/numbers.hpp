// Every number of 0x14052BDA0's yes or no about a man and a place.
#pragma once

namespace pes::man_and_place {

struct Numbers {
  float far_from_holder_squared = 225.f;  // the place 15 m from the man with the ball
  float behind_him_deg = 115.f;           // and this far off the way he faces
  float high_ball_m = 1.5f;
  float far_from_ball_squared = 625.f;    // 25 m
  float very_far_squared = 1600.f;        // 40 m
  int area_bit = 12;                      // of what 0x140A72E70 answers about where the ball is
  float long_way_m = 30.f;                // along the pitch
  int looks_from = 3, looks = 2;          // two answers of 0x140A58320 about his player
  float toward_deg = 45.f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::man_and_place
