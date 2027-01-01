// Where a point falls square onto a segment, judged on the ground. No address of PES's here.
#pragma once
#include "../team_shape.hpp"

namespace pes::segment_foot {

using shape::Vec3;

inline constexpr float kNoLength_m2 = 1.1920929e-07f;  // a segment shorter than this on the ground has no direction (the float epsilon)
inline constexpr float kNoFoot = -1.0f;              // handed back as the height when there is none

// The share of the way from `a` to `b` at which `p` falls square onto it; false when there is no length or it falls beyond an end.
inline bool ShareAlong(const Vec3& a, const Vec3& b, const Vec3& p, float& share) {
  const float x = b.x - a.x, z = b.z - a.z;
  const float length = z * z + x * x;
  if (kNoLength_m2 > length) return false;
  const float atPoint = x * p.x + p.y * 0.0f + z * p.z;  // PES's dot product keeps the height's term, times nothing
  const float atStart = x * a.x + 0.0f + z * a.z;
  share = (atPoint - atStart) / length;
  return !(0.0f > share) && !(share > 1.0f);
}

}  // namespace pes::segment_foot
