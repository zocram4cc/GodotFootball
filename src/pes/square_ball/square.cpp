#include "square.hpp"

namespace pes::square_ball {

bool SameSideOf(float man, float one, float other) { return (0.0f > one - man ? -1.0f : 1.0f) == (0.0f > other - man ? -1.0f : 1.0f); }

float Squared(const Spot& from, const Spot& to) {
  const float across = from.across - to.across, up = from.up - to.up;
  return across * across + up * up;
}

unsigned LookAhead(float fps, const Numbers& numbers) { return unsigned(long(fps * numbers.their_seconds + 0.5f)); }

}  // namespace pes::square_ball
