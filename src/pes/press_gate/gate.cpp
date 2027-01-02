#include "gate.hpp"

namespace pes::press_gate {

bool Passes(Match& m, uint32_t player, int kind, const Numbers& n) {
  constexpr uint32_t kPlayers = 22;
  if (m.BallHeight() > n.ball_high || m.TeamsManForTheBall() < kPlayers) return false;
  if (m.TeamSaysYes() || m.AskedOfTheSide(n.asked) || m.TeamsCount() >= n.many || kind == n.always_kind || m.AnotherTest(player)) return true;
  return !(m.OffOurAttack(player) > n.facing_off);
}

}  // namespace pes::press_gate
