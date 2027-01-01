// Every number of PES's 0x1406792A0, whether a ball past a point before the goal counts. Values are PES2021.exe's.
#pragma once

namespace pes::ball_across_goal {

struct Numbers {
  float inside_post_m = 0.6f;      // so far inside the posts and further in, the point is "before the goal"
  float before_line_m = 2;         // there a point so near the goal line counts at once
  float back_way_deg = 100;        // the ball's way against his side's: up to this it does not matter where the man is
  int last_tick = 249;
  float fast_metres = 40000, seconds_in_an_hour = 3600;  // 40 km/h
  float least_deg = 50, most_deg = 125;
};

inline constexpr Numbers kPes{};

}  // namespace pes::ball_across_goal
