// 0x140617A10: is a man of the side free in front of goal.
#include <cmath>

#include "men.hpp"

namespace pes::cross_men {

uint32_t FreeManForTheCross(Match& m, const Numbers& n, int side) {
  constexpr int kPositionLeftOut = 9;  // OPEN
  const uint32_t crosser = m.CrossingMan(side);
  if (crosser >= kPlayers) return kNobody;
  const Vec3 point = m.Point4DB20(m.Forward(side));
  const Vec3& his = m.Place(crosser);
  const float box_half = m.BoxHalfWidth();
  const Ranking& list = m.RankedFromMan(crosser);
  for (uint32_t k = 0; k < kTeam; ++k) {
    const uint32_t mate = uint32_t(side < 2 ? list.entry[side * kTeam + k].man : list.entry[0].man);
    if (mate >= kPlayers || mate == crosser) continue;
    if (m.PositionOf(side, mate % kTeam) == kPositionLeftOut) continue;
    if (list.entry[(mate >= kTeam ? kTeam : 0) + list.place_of[mate]].squared_m > n.near_goal_m2) continue;
    if (m.CrossReaches(mate, m.Ball(), point, n.reach_m, n.room_m)) return mate;
    if (!(std::fabs(his.z) > box_half)) continue;
    if (m.CrossReaches(mate, his, point, n.reach_m, n.room_m)) return mate;
  }
  return kNobody;
}

}  // namespace pes::cross_men
