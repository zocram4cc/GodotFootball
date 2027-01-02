#include "support_place.hpp"

#include <cmath>
#include <cstddef>

#include "numbers.hpp"

namespace pes::support_place {

float MapValue(const float* map, uint16_t column, uint16_t row, int layer) {
  if (column >= kMapColumns || row >= kMapRows || layer >= kMapLayers) return 0;
  const auto of = [&](int64_t which) { return map[(which * kMapColumns + column) * kMapRows + row]; };
  // PES's order of adding.
  const auto sum = [&](float value, int from, int to) {
    for (int k = from; k <= to; ++k) value += of(k);
    return value;
  };
  switch (layer) {
    case kAllOfFirstTeam: return sum(of(1) + of(0), 2, 11);
    case kAllOfSecondTeam: return sum(of(13) + of(12), 14, 23);
    case kThreeLayersFrom24: return sum(0, 24, 26);
    case kFiveLayersFrom27: return sum(0, 27, 31);
    default: return of(layer);
  }
}

float LooksTowards(const Heading& man) {
  constexpr float kHalfTurn = 180, kTurn = 360;
  float turn = man.wanted_degrees - man.body_degrees;
  if (std::fabs(turn) > kHalfTurn) turn -= (turn < 0 ? -1.0f : 1.0f) * kTurn;
  const bool under_way = man.turning && std::fabs(turn) > kNumbers.turn_that_counts_degrees && man.frames != 0 &&
                         float(man.frame) > float(man.frames) * kNumbers.part_of_the_turn_before_it_counts;
  return under_way ? man.wanted_degrees : man.body_degrees;
}

bool TakerHasHisOwnLook(const Restart& restart) {
  if (restart.play == 2) return uint32_t(restart.step - 2) <= 1;
  return restart.play == 3 && restart.kind == 2;
}

int TeamOfMan(int man) { return man >= 11 && man < 22 ? 1 : 0; }

bool WishHolds(int which, float ball_height_metres) { return uint32_t(which) > 2 || !(ball_height_metres > kNumbers.ball_too_high_metres); }

bool InRectangle(const Point& centre, float length_x, float width_z, const Point& point) {
  const float half_x = length_x * 0.5f, half_z = width_z * 0.5f;
  return point.x > centre.x - half_x && half_x + centre.x > point.x && point.z > centre.z - half_z && half_z + centre.z > point.z;
}
float SquaredDistance(const Point& point, const Point& centre) {
  const float x = point.x - centre.x, y = point.y - centre.y, z = point.z - centre.z;
  return y * y + x * x + z * z;
}
bool InCircle(float squared_distance, float radius) { return radius * radius > squared_distance; }
bool BeyondRing(float squared_distance, float outer_radius) { return squared_distance > outer_radius * outer_radius; }
bool OutsideHole(float squared_distance, float inner_radius) { return !(inner_radius * inner_radius > squared_distance); }
bool InSector(float off_middle_degrees, float width_degrees) { return !(std::fabs(off_middle_degrees) > width_degrees * 0.5f); }

}  // namespace pes::support_place
