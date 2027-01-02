// 0x140692810: a pass played since his run began ends far from the ball, and the ball is not ahead of him.
#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_first {

bool APassSinceHisRunBegan(Match& match) {
  if (match.ManOnTheBall() < kPlayers) return false;
  const int run = match.TicksHisRunHasLasted();
  if (match.TicksSinceLastTouch() > run) return false;
  const int kind = match.LastTouchKind();
  const bool pass = kind == pes::touch::Event::kPass1 || kind == pes::touch::Event::kPass2 || kind == pes::touch::Event::kPass3 ||
                    kind == pes::touch::Event::kPass16;
  // A second old at most.
  return pass && match.TicksSinceLastTouch() <= match.WholeFramesPerSecond();
}

bool PassWentShortBehindHim(Match& match) {
  if (!APassSinceHisRunBegan(match)) return false;
  const uint32_t man = match.Man();
  const float forward = match.Forward();
  if (forward * match.Ball().x > forward * match.Position(man).x) return false;
  const Vec3 to = match.LastTouchGoesTo(), ball = match.Ball();
  const float x = to.x - ball.x, z = to.z - ball.z;
  return !(kNumbers.pass_far_squared > z * z + x * x);
}

}  // namespace pes::stop_first
