// Is a man of that side inside a cone from a point (0x14061B3A0)? Each is taken where he will be in some ticks. No numbers of its own.
#pragma once
#include <cmath>
#include <cstdint>

namespace pes::side_in_cone {

struct Cone {
  float reach_m, heading_deg, width_deg;
  uint8_t ticks_ahead;
  int skipped;  // bit k leaves out the side's k-th man
};

// World: LooksAtMan(man), X(), Z(), VelocityX(), VelocityZ(), Bearing(dx, dz), Difference(from, to).
template <typename World>
bool HasAManInside(World& he, int side, float x, float z, const Cone& cone) {
  constexpr int kMen = 11;
  for (int k = 0; k < kMen; ++k) {
    const int man = side * kMen + k;
    if (static_cast<unsigned>(man) > 21 || ((cone.skipped >> k) & 1) != 0) continue;
    he.LooksAtMan(man);
    const float ticks = float(cone.ticks_ahead);
    const float at_z = ticks * he.VelocityZ() + he.Z(), at_x = ticks * he.VelocityX() + he.X();
    const float off_z = z - at_z, off_x = x - at_x;
    if (off_z * off_z + off_x * off_x > cone.reach_m * cone.reach_m) continue;
    const float bearing = at_z == z && at_x == x ? 0.0f : he.Bearing(at_x - x, at_z - z);
    if (!(std::fabs(he.Difference(cone.heading_deg, bearing)) > cone.width_deg * 0.5f)) return true;
  }
  return false;
}

}  // namespace pes::side_in_cone
