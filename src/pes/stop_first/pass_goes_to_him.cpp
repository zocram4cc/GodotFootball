// 0x1405A7D10: a pass is going to him.
#include <cmath>

#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_first {
namespace {

bool IsAPlayingMotion(int motion) {
  // INF: the motions of a ball played to somebody (short pass and three more).
  constexpr uint64_t kPlaying = 1ULL << 9 | 1ULL << 31 | 1ULL << 37 | 1ULL << 41;
  return uint32_t(motion) <= 41 && (kPlaying >> motion & 1);
}

// Whether he is the only team-mate of the list where the giver's kick goes.
bool IsTheOnlyOneWhereTheKickGoes(Match& match, uint32_t giver) {
  const uint32_t man = match.Man();
  const float kick = match.KickHeading(giver);
  const int side = man >= kTeamSize && man < kPlayers;
  bool him = false;
  for (int at = 0; at < int(kTeamSize); ++at) {
    const uint32_t other = match.Nearest(side, at);
    if (other >= kPlayers || other == giver) continue;
    if (!(kNumbers.kick_towards_deg > std::fabs(match.Turn(match.BearingBetween(giver, other), kick)))) continue;
    if (!(kNumbers.kick_reach_squared > match.DistanceSquared(giver, other))) continue;
    if (other != man) return false;
    him = true;
  }
  return him;
}

}  // namespace

bool PassGoesToHim(Match& match, bool or_a_look) {
  const uint32_t man = match.Man();
  uint32_t giver = match.ManOnTheBall();
  if (giver >= kPlayers) giver = match.PassedTo();
  if (giver >= kPlayers) return false;
  if (or_a_look) {
    const Vec3 his = match.Position(man), ball = match.Ball();
    const float x = ball.x - his.x, z = ball.z - his.z;
    if (kNumbers.giver_near_squared > z * z + x * x) {
      const float facing = match.Facing(giver);
      const float bearing = match.BearingFromBall(man);  // does the giver face from the ball to him?
      if (kNumbers.giver_faces_him_deg > std::fabs(match.Turn(facing, bearing))) return true;
    }
  }
  const int action = match.Action(giver);
  Match::Asked asked;
  const Match::Passing pass = match.PassOf(giver, &asked);
  if (pass.after == 0 && pass.target == man) return true;
  if (IsAPlayingMotion(asked.motion) && asked.target == man && pass.after == 0) return true;
  if (!IsAPlayingMotion(action) || pass.after != 0) return false;
  return IsTheOnlyOneWhereTheKickGoes(match, giver);
}

}  // namespace pes::stop_first
