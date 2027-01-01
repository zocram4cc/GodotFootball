// May this place be given to a man whose side has called him somewhere? Rules only; pes_adapter.cpp answers from PES's match.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::called_place {

enum Call { kNone = 0, kCentral = 1, kWide = 2, kChannel = 3, kAcross = 4 };  // named after what each allows

template <typename Him>
bool MayBeSentThere(Him& he, const Numbers& n) {
  const int call = he.HisCall(n.word);
  const float z = he.PlaceAcross();
  switch (call) {
    case kCentral: return !(std::fabs(z) > he.GoalAreaHalfWidth() + n.by_goal_area_m);
    case kWide: return !(he.BoxHalfWidth() + n.outside_area_m > std::fabs(z));
    case kChannel: return !(he.GoalAreaHalfWidth() + n.by_goal_area_m > std::fabs(z)) && !(std::fabs(z) > he.BoxHalfWidth());
    case kAcross: {  // over to the side the call names: from the ball and from where he will be
      if (n.from_ball_across_m > std::fabs(z - he.BallAcross())) return false;
      he.LooksAhead(n.ahead_s);
      if (n.off_the_attack_deg > he.DegreesFromTheAttack()) return false;
      const float side = he.CalledSide();
      if ((0 > z - he.BallAcross() ? -1.f : 1.f) != side) return false;
      return (0 > z - he.AcrossThen() ? -1.f : 1.f) == side;
    }
    default: return true;
  }
}

}  // namespace pes::called_place
