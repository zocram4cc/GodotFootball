// 0x140632BC0.
#include "ball_man.hpp"

namespace pes::ball_man {

uint32_t ManOnOrForTheBall(Match& match, uint32_t side) {
  const uint32_t carrier = match.ManOnTheBall();
  const uint32_t going = match.ManForTheBall(side <= 1 ? side == 0 : 0);
  if (carrier < kPlayers) return carrier;
  if (going >= kPlayers) return kNobody;
  switch (match.Action(going)) {
    case 17: case 20: case 80: case 82: case 87: return kNobody;  // motions in which he cannot take it, INF
    default: return going;
  }
}

}  // namespace pes::ball_man
