// What an unordered comparison does is PES's.
#include "rules.hpp"

#include <cmath>

namespace pes::eased_step {

float Share(float measure, float full) {
  if (full >= measure) return 1.0f;
  if (measure >= kNumbers.none_from) return 0.0f;
  return (measure - kNumbers.none_from) / (full - kNumbers.none_from);
}

float Step(float target, float current, float turns, float share) { return share * (std::fabs(target - current) / turns); }

}  // namespace pes::eased_step
