// Is what has just happened neither a ball on target nor a ball back to the keeper? (0x14050CDA0 asks; INF from its tests.) PES keeps the last eight
// events of the ball, newest first. It is no when a ball that an opponent's side played still heads inside the posts (2 m to spare) of the goal of the
// man asked about, or when his own side has just given it to its goalkeeper by an event of kind 8 or 10.
#pragma once
#include <cmath>
#include <cstdint>

namespace pes::support_place {

inline constexpr int kEvents = 8;
inline constexpr int kKindIgnored = 14, kKindAfterShot = 5;

// The ball from `before` to `after`, x along the pitch towards the goal when times `direction`: does it miss the goal line inside the posts?
inline bool MissesTheGoal(float after_x, float after_z, float before_x, float before_z, float direction, float line_x, float post_z) {
  const float advance = (after_x - before_x) * direction;
  if (!(advance > 0)) return true;
  const float share = (line_x - before_x * direction) / advance;
  return std::fabs(share * (after_z - before_z) + before_z) > post_z + 2.0f;
}

}  // namespace pes::support_place
