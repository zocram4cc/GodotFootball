// 0x140692580: a long pass since his run began, and he is not running on to it.
#include <cmath>

#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_first {

bool LongPassHeIsNotRunningOnTo(Match& match) {
  if (!APassSinceHisRunBegan(match)) return false;
  const uint32_t man = match.Man();
  const Vec3 to = match.LastTouchGoesTo(), ball = match.Ball();
  const float x = to.x - ball.x, z = to.z - ball.z;
  if (kNumbers.long_pass_squared > z * z + x * x) return false;  // a distance that is no number counts as long, as PES
  const float heading = match.Heading();
  if (std::fabs(match.Turn(heading, match.Course(man))) > kNumbers.running_on_deg) return true;
  const Vec3 v = match.Velocity(man);
  const float speed = std::sqrt(v.z * v.z + v.x * v.x);
  return match.PerTick(kNumbers.too_slow_kmh) > speed;
}

}  // namespace pes::stop_first
