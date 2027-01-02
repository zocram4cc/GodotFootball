// Every number of 0x140644B80: a ball wide, few mates in the middle.
#pragma once

namespace pes::wide_ball {

struct Numbers {
  float short_of_box_m = 12.f;    // he is no farther than this short of their box
  float outside_box_m = 4.f;      // the ball this far outside the box's width
  int waiting_task = 38;          // of a mate's slot word at the team's +0xA2A0: counts as in the middle (INF)
  int most_in_middle = 1;
  int near_rank = 1;              // he is among the two nearest to the man with the ball
  float wide_deg = 120.f, wide_m = 7.f;   // the two questions to 0x140A4E720 about the man with the ball
  float narrow_deg = 80.f, narrow_m = 15.f;
  float third_mate_squared = 169.f;  // 13 m
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::wide_ball
