// Who goes in for the cross, and who may be left out of it.
#include <cmath>

#include "men.hpp"

namespace pes::cross_men {

namespace {
constexpr int kOrderHoldsHim = 8, kRoleAtTheEdge = 38;  // OPEN
constexpr int kBackRoles = 3, kSettingKeepsAll = 2, kNoteOfThem = 1;
}  // namespace

bool IsOneGoingIn(Match& m, const Numbers& n, int32_t man) {
  const int side = SideOf(man);
  const int8_t forward = m.Forward(side);
  const uint8_t wanted = m.MenForTheCross(side);
  uint32_t holder = m.BallHolder();
  if (holder >= kPlayers) holder = m.NextOnBall();
  if (holder >= kPlayers) holder = m.SideMan78(side);

  const int other = side < 2 ? side ^ 1 : 0;
  const float ahead = float(forward);
  const float their_line = m.LineOfSide44(other);
  const float goal_area = m.GoalAreaHalfWidth();
  const float box_x = ahead * m.BoxLine();
  const Ranked* list = m.RankedFromGoal(forward);

  // The side's men from the nearest to the goal down: the first `wanted` who can go are the ones who do.
  uint8_t going = 0, looked_at = 0;
  for (uint32_t k = 0; k < kTeam; ++k) {
    const uint32_t mate = uint32_t(list[side * kTeam + k].man);
    if (going >= wanted) return false;
    if (mate >= kPlayers || !m.OnPitch(mate) || holder == mate) continue;
    if (m.ManOrdered(side, mate) || m.TeamOrder(side, kOrderHoldsHim, uint32_t(man))) continue;
    const bool cross_on = m.CrossIsOn(side, mate);
    if (!cross_on && !m.MayGoForACross(mate)) continue;

    const uint32_t number = mate % kTeam;
    const Vec3& at = m.Place(mate);
    // Level with the ball: only for a crosser with room, from the edge of the box on.
    if (n.level_with_the_ball_m > std::fabs(at.z - m.Ball().z)) {
      if (!m.CrosserHasRoom(side) || goal_area > std::fabs(at.z)) continue;
      const float up = ahead * at.x, box = m.BoxLine();
      if (box - n.short_of_box_level_m > up) continue;
      if (box - n.asked_aside_short_of_box_m > up && !m.MovedAside(mate, n.aside_margin_m)) continue;
      const float ball_up = ahead * m.Ball().x;
      // PES takes the mate's x from the ball's z here.
      if (ahead * at.x > ball_up && !(std::fabs(at.x - m.Ball().z) <= n.abreast_m) && m.BoxLine() - n.short_of_box_ahead_m > ball_up) continue;
    }
    // Wider than the ball on the ball's side.
    const float ball_z = m.Ball().z;
    if (std::fabs(at.z) > std::fabs(ball_z) && (0.0f > ball_z) == (0.0f > at.z)) continue;

    ++looked_at;
    const int role = m.RoleOfPlan(side, number);
    // Where the cross is on, the first two whose role is above the back ones go without being near the line or past the box.
    if (looked_at > 2 || role <= kBackRoles || !cross_on) {
      if (!(std::fabs(at.x - their_line) <= n.near_their_line_m) && !m.Past(box_x, at.x, uint8_t(forward), n.past_box_slack_m)) continue;
    }
    if (m.StaysBack(uint32_t(man))) continue;  // PES asks it of the man, not of the mate
    if (mate == uint32_t(man)) return true;
    ++going;
  }
  return false;
}

bool NobodyElseToStayOut(Match& m, const Numbers& n, int32_t man) {
  const int side = SideOf(man);
  if (m.CrossSetting(side) > kSettingKeepsAll) return false;
  const uint32_t number = NumberOf(uint32_t(man));
  if (m.PlanNote7BE0(side, number) != kNoteOfThem) return false;
  if (m.ManOrdered(side, uint32_t(man)) || m.TeamOrder(side, kOrderHoldsHim, uint32_t(man))) return false;
  const float box_half = m.BoxHalfWidth();
  if (std::fabs(m.PlanAcross(side, number)) > box_half) return false;
  if (m.RoleOfPlan(side, number) >= n.first_role_left_out) return false;
  const int8_t forward = m.Forward(side);
  const uint8_t place = m.PlaceInOtherRanking(forward, uint32_t(man));
  if (uint32_t(man) >= kPlayers || place < n.least_place) return false;

  const Vec3& me = m.Place(uint32_t(man));
  for (uint32_t k = 0; k < kTeam; ++k) {
    const uint32_t mate = uint32_t(side) * kTeam + k;
    if (mate == uint32_t(man) || mate >= kPlayers || !m.OnPitch(mate) || m.PlanNote7BE0(side, k) != kNoteOfThem) continue;
    if (m.ManOrdered(side, mate) || m.TeamOrder(side, kOrderHoldsHim, mate)) continue;
    const Vec3& at = m.Place(mate);
    if (float(forward) * at.x > float(forward) * me.x) continue;
    if (std::fabs(m.PlanAcross(side, k)) > box_half) continue;
    const int role = m.RoleOf(side, k);
    if (role == kRoleAtTheEdge) continue;
    // PES hands the mate's role over where the man would go.
    if (!m.Check5A4790(role)) return false;
  }
  return true;
}

}  // namespace pes::cross_men
