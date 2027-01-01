// 0x140692A00: a forward pass since his run began stops short of him.
#include <cmath>

#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_first {

bool PassStopsShortOfHim(Match& match) {
  if (!APassSinceHisRunBegan(match)) return false;
  const uint32_t man = match.Man();
  if (!match.IsPast(match.Ball().x, match.Position(man).x, kNumbers.ball_behind_him_m)) return false;
  const float forward = match.Forward();
  const Vec3 to = match.LastTouchGoesTo(), ball = match.Ball();
  if (forward * ball.x > forward * to.x) return false;
  const float length = std::fabs(to.x - ball.x);
  const bool long_one = !(kNumbers.long_forward_m > length);
  if (!(length > kNumbers.short_forward_m)) return long_one;
  return match.IsBeyond(kNumbers.beyond_margin_m) || long_one;
}

}  // namespace pes::stop_first
