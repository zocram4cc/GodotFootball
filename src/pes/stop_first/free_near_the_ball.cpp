// 0x14068A730: in one of three runs, ahead of a line, near the ball and with nobody by him.
#include <cmath>

#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_first {

bool FreeNearTheBall(Match& match, int run) {
  if (uint32_t(run - kNumbers.first_free_run) > 2) return false;
  if (!match.IsBeyond(kNumbers.free_beyond_margin_m)) return false;
  const uint32_t man = match.Man();
  const Vec3 his = match.Position(man), ball = match.Ball();
  const float z = his.z - ball.z;
  if (kNumbers.wide_from_m <= std::fabs(his.z)) {
    const float x = his.x - ball.x;
    if (z * z + x * x > kNumbers.wide_reach_squared) return false;
  } else {
    if (std::fabs(z) > kNumbers.inside_across_m) return false;
    if (!(std::fabs(his.x - ball.x) <= kNumbers.inside_along_m) && !match.IsPast(his.x, ball.x, 0.0f)) return false;
  }
  if (match.OpponentWithin(kNumbers.free_space_m)) return false;
  return match.Forward() * his.x <= match.BoxLine() + kNumbers.past_box_line_m;
}

}  // namespace pes::stop_first
