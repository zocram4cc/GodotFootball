#include "mate.hpp"

#include <cmath>

namespace pes::mate_across {

int MateGoingThere(Asks& ask, float asked_with, const Numbers& numbers) {
  for (int number = 0; number < 11; ++number) {
    if (!ask.IsAMate(number) || ask.Order(number) != numbers.order) continue;
    const float ranked = ask.Ranked(number);
    if (ranked > numbers.most_ranked || ranked > asked_with) continue;
    const float target_z = ask.TargetZ(number);
    if (!(std::fabs(ask.SpotZ() - target_z) > numbers.across_m)) return number;
  }
  return -1;
}

}  // namespace pes::mate_across
