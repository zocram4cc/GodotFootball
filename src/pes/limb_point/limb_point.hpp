// A point a fifth of his height out along one of two limbs (which pair: OPEN): the limb's joint plus that offset, turned as the limb is.
#pragma once

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::limb_point {

using carrier::Vec3;

template <typename He>
Vec3 PointOnTheLimb(He& he, const Numbers& n, bool second) {
  const float height = he.Height();
  const Vec3 joint = he.Joint(second);
  const Vec3 offset = {height * n.forward_share, height * n.up_share, height * (second ? -0.f : 0.f)};
  const Vec3 turned = he.TurnedAsTheLimb(second, offset);
  return {joint.x + turned.x, joint.y + turned.y, joint.z + turned.z};
}

}  // namespace pes::limb_point
