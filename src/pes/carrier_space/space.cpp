#include "space.hpp"

#include <algorithm>
#include <cmath>

#include "../angles.hpp"

namespace pes::carrier_space {

float LooksFor(float attack, float to_the_place, const Numbers& numbers) {
  const auto& n = numbers.mate.opponents;
  const float turn = Signed(Wrapped(to_the_place) - Wrapped(attack)) * n.turn_part;
  return Wrapped(std::clamp(turn, -n.turn_most, n.turn_most) + attack);
}

float Reach(float along, float across, const Numbers& numbers) {
  const auto& n = numbers.mate.opponents;
  const float part = along <= n.near ? 0.0f : along >= n.far ? 1.0f : (along - n.near) / (n.far - n.near);
  // the sides PES's minss and maxss take for a NaN
  const float most = part * n.reach_adds + n.reach, reach = (across < most ? across : most) + n.reach_more;
  return n.reach_least > reach ? n.reach_least : reach;
}

}  // namespace pes::carrier_space
