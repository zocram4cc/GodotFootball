// 0x14062F8C0: the sides still open, as two bits.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::side_room {

inline constexpr uint8_t kFirst = 1, kSecond = 2, kBoth = 3;

// The man's place in his line: at an end of the line only the outer side is his (0 the first man, count - 1 the last).
inline uint8_t ByPlaceInLine(int line, int asked_line, int number_in_line, int men_in_line, bool wide_team_kind, bool marked) {
  if (line != asked_line || asked_line == 2) return kBoth;
  if (asked_line != 0 && !(wide_team_kind && marked)) return kBoth;
  if (number_in_line == 0) return kSecond;
  return number_in_line == ((men_in_line - 1) & 0xFFFFFFFF) ? kFirst : kBoth;
}

inline float Wrapped(float degrees) {
  if (!(std::fabs(degrees) <= 180.0f)) degrees -= (0.0f > degrees ? -1.0f : 1.0f) * 360.0f;
  return degrees;
}

inline float Normalised(float degrees) {
  if (0.0f > degrees) return degrees + 360.0f;
  if (degrees >= 360.0f) return degrees - 360.0f;
  return degrees;
}

// `from_goal`: deg, the bearing from the other goal to his spot; `spot_z` as the team sees it.
inline uint8_t BySpot(const Numbers& n, uint8_t sides, float from_goal, float spot_z, uint8_t flags) {
  const float turned = from_goal - 90.0f;
  if (std::fabs(Wrapped(turned)) > n.square_deg - ((flags & 1) ? 0.0f : n.widen_deg) && 0.0f > spot_z) sides &= ~kFirst;
  if (std::fabs(Wrapped(turned)) > n.square_deg - ((flags & 2) ? 0.0f : n.widen_deg) && spot_z >= 0.0f) sides &= ~kSecond;
  return sides;
}

struct Going {
  float from_target_x, from_target_z;  // his place less his target
  float way;                           // deg, to the target
  float team_way;                      // deg
  float target_x, target_z;            // as the team sees it
};

inline uint8_t ByTarget(const Numbers& n, uint8_t sides, const Going& going, float first_x, float first_z, float second_x,
                        float second_z, uint8_t flags) {
  const float keep = (flags & 1) ? 0.0f : n.margin_m;
  const float widen = (flags & 1) ? 0.0f : n.widen_deg;  // PES goes by the first side's flag for both
  const float square = going.from_target_z * going.from_target_z + going.from_target_x * going.from_target_x;
  const float off_way = std::fabs(Wrapped(Normalised(going.way) - going.team_way));
  const auto close_to = [&](float x, float z, float radius) {
    const float dz = z - going.target_z, dx = x - going.target_x;
    const float reach = radius + n.taken_m;
    return reach * reach > dz * dz + dx * dx;
  };
  const auto asks_the_spot = [&](float margin) {
    const float near = margin + n.near_m;
    return near * near > square || off_way > n.toward_deg - widen;
  };
  if (asks_the_spot(keep) && close_to(first_x, first_z, keep)) sides &= ~kFirst;
  const float second_keep = (flags & 2) ? 0.0f : n.margin_m;
  if (asks_the_spot(second_keep) && close_to(second_x, second_z, second_keep)) sides &= ~kSecond;
  return sides;
}

}  // namespace pes::side_room
