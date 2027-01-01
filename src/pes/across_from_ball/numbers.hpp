// Every number of 0x140616CB0: a man across the pitch from the ball.
#pragma once

namespace pes::across_from_ball {

struct Numbers {
  float first_margin = -1.2f, second_margin = -7.5f;  // the two questions to 0x140A4C9A0: the first must be no, the second yes
  float across_least_m = 7.f, across_most_m = 20.f, along_most_m = 14.f;
  float ball_squared_m = 169.f;   // 13 m
  float line_margin_m = 4.5f;     // to 0x140A4C720
  float other_along_least_m = 1.f, other_across_most_m = 2.f;  // the man 0x140A62850 names
  float room_deg = 60.f, room_m = 7.f;                         // to 0x140A53DA0
  float against_deg = 115.f;      // the man with the ball faces no farther off his team's way
  float pace_mps = 0.6944444179534912f;
  float running_kmh = 16.f;
  float to_the_ball_deg = 45.f;   // running, he must not head this near the ball's side
  float other_side_deg = 22.f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::across_from_ball
