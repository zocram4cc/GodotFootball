// Is the cross the man on the ball is about to play, or playing, meant for this man.
#include <cmath>

#include "men.hpp"

namespace pes::cross_men {

namespace {
constexpr int kKicking = 2, kKickingToAMan = 3;  // the record's +0x1494, OPEN
constexpr int kMoveOfACross = 8, kNoMan24 = 24;
constexpr uint64_t kKickMoves = 7015829078784;  // moves 8, 9, 31, 32, 37, 38, 41 and 42 by PES's mask
constexpr int kLastMove = 42;

bool IsKickMove(int move) { return move >= 0 && move <= kLastMove && (kKickMoves >> move & 1); }
}  // namespace

bool CrossIsForHim(Match& m, const Numbers& n, int32_t man) {
  const uint32_t crosser = m.CrossingMan(SideOf(man));
  if (crosser >= kPlayers || m.Record1494(crosser) != kKicking) return false;
  if (m.Record14(crosser) == kMoveOfACross && m.Record1C(crosser) == man) return true;
  if (m.Doing(crosser) != kMoveOfACross) return false;
  // Else by where the kick points: near enough in direction, not too close and not too far.
  const float to_him = m.DirectionFromTo(crosser, uint32_t(man));
  const float squared = m.Squared4C8EA0(crosser, uint32_t(man));
  const float off = std::fabs(m.AngleBetween(to_him, m.KickHeading(crosser)));
  return n.cone_deg > off && squared > n.nearest_m2 && n.farthest_m2 > squared;
}

bool CrossMayBeForHim(Match& m, const Numbers& n, int32_t man, bool by_his_move) {
  const uint32_t crosser = m.CrossingMan(SideOf(man));
  if (crosser >= kPlayers || crosser == uint32_t(man)) return false;
  // The ball almost at his feet.
  if (m.Record48(crosser) == kNoMan24) {
    const uint32_t index = m.Depth247BE(crosser) + (crosser >= kTeam ? kTeam : 0);
    if (n.at_his_feet_m2 > m.RankDistance247(index) && !m.MovedAside(uint32_t(man), n.at_his_feet_margin)) return true;
  }

  bool ask_named = true;
  if (m.HumanSteers(crosser)) {
    // Where a person aims.
    if (uint8_t(m.Record45(crosser) - 2) <= 1) {
      if (n.stick_cone_deg > std::fabs(m.AngleBetween(m.Record38(crosser), m.DirectionStick(uint32_t(man))))) return true;
    }
    ask_named = false;
  }
  if (ask_named && m.Record13AC(crosser) == kNoMan24 && m.Record13C4(crosser) == man) return true;

  const int kick = m.Record1494(crosser);
  if (uint32_t(kick - kKicking) > 1 && m.Record20(crosser) != kNoMan24) return false;
  if (kick == kKickingToAMan) {
    const int named = m.Record1490(crosser);
    if (named == man) return true;
    if (uint32_t(named) < kPlayers) return false;
  }
  if (by_his_move && IsKickMove(m.Record14(crosser)) && m.Record1C(crosser) == man) return true;

  if (!IsKickMove(m.Doing(crosser))) return false;
  const float to_him = m.DirectionFromTo(crosser, uint32_t(man));
  const float squared = m.Squared4C8EA0(crosser, uint32_t(man));
  const float off = std::fabs(m.AngleBetween(to_him, m.KickHeading(crosser)));
  return n.cone_wide_deg > off && n.farthest_m2 > squared;
}

bool NoMateBeforeHim(Match& m, const Numbers&, int32_t man) {
  constexpr int kMiddle = 2, kOrderForTwos = 4;  // OPEN
  const uint32_t number = NumberOf(uint32_t(man));
  const int side = SideOf(man);
  const int value = m.Value8E08(side, number);
  if (value > kMiddle || m.FourMenForced(side)) return true;
  if (m.Check5AAF00(side)) return true;
  if (value == kMiddle && m.TeamOrder(side, kOrderForTwos, kNobody)) return true;

  const bool in_the_way = m.InTheWayToGoal(uint32_t(man));
  const Vec3& me = m.Place(uint32_t(man));
  const Vec3& ball = m.Ball();
  const float dz = me.z - ball.z, dx = me.x - ball.x;
  const float mine = dz * dz + dx * dx;
  for (uint32_t k = 0; k < kTeam; ++k) {
    const uint32_t mate = uint32_t(side) * kTeam + k;
    if (mate >= kPlayers || !m.OnPitch(mate) || mate == uint32_t(man)) continue;
    if (m.Value8E08(side, k) > kMiddle || m.Value8E08(side, k) == 0 || !m.InTheWayToGoal(mate)) continue;
    if (!in_the_way) return false;
    const Vec3& at = m.Place(mate);
    const float z = at.z - ball.z, x = at.x - ball.x;
    if (!(z * z + x * x > mine)) return false;
  }
  return true;
}

}  // namespace pes::cross_men
