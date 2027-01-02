// A point by a post of the goal attacked (0x14211F930): which post follows from which way a man's angle lies off the side's heading.
#pragma once

namespace pes::goal_corner {

inline constexpr float kInsidePost_m = 0.6521155834197998f, kHalfTurn = 180.0f, kTurn = 360.0f;

// The post's sign across. `end` is the goal's sign along the pitch.
inline float PostSide(float angle, float heading, float end) {
  if (!(0.0f <= heading)) heading = heading + kTurn;
  else if (!(heading < kTurn)) heading = heading - kTurn;
  float off = angle - heading;
  if (!((off < 0.0f ? -off : off) <= kHalfTurn)) off = off - (0.0f <= off ? 1.0f : -1.0f) * kTurn;
  const float v = 0.0f > off ? end : -end;
  return 0.0f > v ? -1.0f : 1.0f;
}
inline float Across(float goal_half_width, float post) { return (goal_half_width - kInsidePost_m) * post; }
inline float Height(float goal_height) { return (goal_height + goal_height) / 3.0f; }

}  // namespace pes::goal_corner
