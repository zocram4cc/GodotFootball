// The ways round the goalkeeper, from the one nearest his team's heading (0x1421334D0).
#pragma once
#include <cmath>

#include "angle.hpp"

namespace pes::keeper_clear_way {

struct Way {
  float heading_deg;
  float off_deg;  // how far it turns from the team's heading
};

// Way `k` of the fan that starts at the team's heading.
inline Way WayNumber(int k, float team_heading_deg, const Numbers& n) {
  const float heading = InOneTurn(float(k) * n.apart_deg + team_heading_deg, n.turn_deg);
  float off = InOneTurn(heading, n.turn_deg) - InOneTurn(team_heading_deg, n.turn_deg);
  off = ShortWay(off);
  return {heading, std::fabs(off)};
}

}  // namespace pes::keeper_clear_way
