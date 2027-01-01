// 0x14068A8C0: he is free before their goal, near enough to the ball to be given it.
#include <cmath>

#include "numbers.hpp"
#include "rules.hpp"
#include "way_from_the_ball.hpp"

namespace pes::stop_first {
namespace {

// Whether no opponent by him, towards goal, is as near his planned place as he is.
bool NobodyBeatsHimToHisPlace(Match& match, const Vec3& his, const Vec3& place, int side) {
  const uint32_t man = match.Man();
  const float x = his.x - place.x, z = his.z - place.z;
  const float heading = match.Heading();
  const float own = z * z + x * x;
  const int other_side = match.OtherSideOf(side);
  for (int at = 0; at < kNumbers.markers_asked; ++at) {
    const uint32_t other = match.NearestToHim(other_side, at);
    if (other >= kPlayers) continue;
    // Nearest first: nobody after this one is close.
    if (match.DistanceSquared(man, other) > kNumbers.marker_reach_squared) break;
    if (std::fabs(match.Turn(heading, match.BearingOf(man, other))) > kNumbers.marker_ahead_deg) continue;
    const Vec3 it = match.Position(other);
    const float ox = it.x - place.x, oz = it.z - place.z;
    if (!(oz * oz + ox * ox > own)) return false;
  }
  return true;
}

}  // namespace

bool OpenBeforeGoal(Match& match, bool held) {
  if (held) return false;
  const uint32_t man = match.Man();
  const Vec3 his = match.Position(man);
  if (std::fabs(his.z) > match.GoalAreaHalfWidth() + kNumbers.past_goal_area_side_m) return false;
  if (!match.IsBeyond(kNumbers.open_beyond_margin_m)) return false;
  const Vec3 place = match.PlannedPlace(man), ball = match.Ball();
  const float x = place.x - ball.x, z = place.z - ball.z;
  if (z * z + x * x > kNumbers.place_reach_squared) return false;
  const int side = man >= kTeamSize && man < kPlayers;
  const uint32_t carrier = match.SidesManOnTheBall(side);
  if (carrier >= kPlayers) return false;
  if (match.DistanceToBallSquared(carrier) > kNumbers.at_his_feet_squared) return false;
  const float way = WayFromTheBall(match, place, ball);
  if (match.OpponentInTheCone(carrier, way, kNumbers.pass_cone_deg, kNumbers.pass_cone_reach_m, true)) return false;
  return NobodyBeatsHimToHisPlace(match, his, place, side);
}

}  // namespace pes::stop_first
