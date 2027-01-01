// The ways round the goalkeeper, from the one nearest his team's heading (0x1421334D0).
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::keeper_clear_way {

struct Way {
  float heading_deg;
  float off_deg;  // how far it turns from the team's heading
};

inline float InOneTurn(float deg, const Numbers& n) {
  if (0.0f > deg) return deg + n.turn_deg;
  if (deg >= n.turn_deg) return deg - n.turn_deg;
  return deg;
}

// Way `k` of the fan that starts at the team's heading.
inline Way WayNumber(int k, float team_heading_deg, const Numbers& n) {
  const float heading = InOneTurn(float(k) * n.apart_deg + team_heading_deg, n);
  float off = InOneTurn(heading, n) - InOneTurn(team_heading_deg, n);
  if (std::fabs(off) > n.half_turn_deg) off -= (0.0f <= off ? 1.0f : -1.0f) * n.turn_deg;
  return {heading, std::fabs(off)};
}

}  // namespace pes::keeper_clear_way
