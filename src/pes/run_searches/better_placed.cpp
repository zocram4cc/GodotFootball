// 0x1406431E0: is another of his side better placed than the man, up to where the man stands in the ranking from the goal.
#include <cmath>

#include "searches.hpp"

namespace pes::run_searches {

bool NoBetterPlacedMan(Match& m, const Numbers& n, int32_t man, int32_t& found, bool keep_blocking) {
  const int side = SideOf(man);
  const int8_t forward = m.Forward(side);
  uint32_t passer = m.BallHolder();
  if (passer >= kPlayers) passer = m.NextOnBall();
  if (passer >= kPlayers) passer = m.SideMan78(side);
  const Lines& lines = m.Pitch();
  const float box = lines.box_line, goal_area = lines.goal_area_half_width;
  const Ranking& list = m.RankedFromGoal(forward);

  // Down the ranking to the man himself; the first who may take it is the one compared with him.
  uint32_t better = kNobody;
  uint8_t ahead = 0;
  bool reached = false;
  for (uint32_t k = 0; k < kTeam; ++k) {
    const uint32_t mate = uint32_t(list.entry[side * kTeam + k].man);
    if (mate >= kPlayers || !m.OnPitch(mate) || passer == mate) continue;
    const Vec3& at = m.Place(mate);
    if (mate == uint32_t(man)) {
      reached = true;
      break;
    }
    const float ball_z = m.Ball().z;
    if (n.level_with_the_ball_m > std::fabs(at.z - ball_z)) continue;
    // Wider than the ball on the ball's side.
    if (std::fabs(at.z) > std::fabs(ball_z) && (0.0f > ball_z) == (0.0f > at.z)) continue;
    if (better >= kPlayers && m.RoleOf(side, mate % kTeam) != n.role_left_out && !(m.InTheWayToGoal(mate) && keep_blocking)) better = mate;
    ++ahead;
  }
  if (!reached || ahead < 1 || better >= kPlayers) return true;

  float mine_squared = 0.0f;
  if (uint32_t(man) < kPlayers) mine_squared = list.entry[list.place_of[man] + (man >= int(kTeam) ? kTeam : 0)].squared_m;
  const float mine = std::sqrt(mine_squared);
  const float theirs = std::sqrt(m.SquaredFromRankPoint(list, better));
  if (mine > theirs + n.farther_than_found_m) {
    found = int32_t(better);
    return false;
  }

  const Vec3& me = m.Place(uint32_t(man));
  const Vec3 his = m.Place(better);
  if (!(box - n.short_of_box_for_found_m <= float(forward) * me.x) && !(goal_area + n.beside_goal_area_for_found_m <= std::fabs(his.z)) &&
      !(n.across_of_found_m <= std::fabs(me.z - his.z)) && m.Past(me.x, his.x, uint8_t(forward), n.past_found_m)) {
    found = int32_t(better);
    return false;
  }

  if (!(mine > theirs)) return true;
  if (m.Check644210(uint32_t(man)) || m.Check644F10(uint32_t(man))) return true;
  // PES asks the same two again of the man himself, not of the one found: after two noes they are noes again.
  if (m.Check644210(uint32_t(man)) || m.Check644F10(uint32_t(man))) return false;
  return true;
}

}  // namespace pes::run_searches
