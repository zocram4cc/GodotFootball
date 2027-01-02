// A man's place as another goes for it: the place that other has noted for him if any, and a hand's breadth back and wide.
#pragma once
#include "numbers.hpp"

namespace pes::spot_at_man {

template <typename He>
void PlaceSpot(He& he, const Numbers& n = kPes) {
  he.Spot() = he.HisPlace();
  if (const auto* noted = he.NotedPlace()) he.Spot() = *noted;
  const float direction = he.HisDirection();
  const float z = he.Spot().z;
  he.Spot().x -= direction * n.aside_m;
  he.Spot().z = (0 <= z ? 1.0f : -1.0f) * n.aside_m + z;
}

}  // namespace pes::spot_at_man
