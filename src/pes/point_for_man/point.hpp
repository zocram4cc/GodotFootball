// 0x1406711D0: whether a point suits a man: ahead of where he will be, or not across the ball from him.
#pragma once
#include <cmath>

namespace pes::point_for_man {

struct Numbers {
  float look_ahead_seconds = 0.3f;
  float ahead_deg = 75.0f;       // the way from him to the point this near the team's way
  float close_across_m = 5.0f;   // across the ball's line: this close across the pitch is still fine
  float most_across_m = 8.0f;    // and up to here if the point is near the ball's line
  float point_near_ball_m = 5.5f;
};

inline constexpr Numbers kPes{};

// For a point not ahead of him. z across the pitch.
inline bool NotAcrossTheBall(const Numbers& n, float point_z, float man_z, float ball_z) {
  const float point_off = point_z - ball_z;
  const float point_side = 0.0f > point_off ? -1.0f : 1.0f;
  const float man_side = 0.0f > man_z - ball_z ? -1.0f : 1.0f;
  if (point_side == man_side) return true;
  const float apart = std::fabs(man_z - point_z);
  if (apart > n.most_across_m) return false;
  if (n.close_across_m > apart) return true;
  return n.point_near_ball_m > std::fabs(point_off);
}

}  // namespace pes::point_for_man
