// A place beyond the pitch is brought back on to it along the line from another place (PES's way). No address of PES's here.
#pragma once
#include <cmath>

namespace pes::into_the_field {

struct Point {
  float x, y, z;
};

// `length` and `width` are the most a place may be off the middle, up the pitch and across. `meet` puts where the line from `from` to the place
// crosses the segment a-b into the place, and says whether it does.
template <class Meet>
void Bring(Point& place, float length, float width, Meet meet) {
  if (std::fabs(place.x) > length) {
    const float x = (0 > place.x ? -1.0f : 1.0f) * length, reach = std::fabs(place.z) + 10.0f;
    if (!meet(Point{x, 0, reach}, Point{x, 0, -reach})) place.x = x;
  }
  if (std::fabs(place.z) > width) {
    const float z = (0 > place.z ? -1.0f : 1.0f) * width, reach = std::fabs(place.x) + 10.0f;
    if (!meet(Point{reach, 0, z}, Point{-reach, 0, z})) place.z = z;
  }
}

}  // namespace pes::into_the_field
