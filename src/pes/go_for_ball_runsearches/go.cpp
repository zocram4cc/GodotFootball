#include <cmath>

#include "go.hpp"

namespace pes::go_for_ball {

namespace {

constexpr uint32_t kKindsLeftAlone = 25632;  // events 5, 10, 13 and 14
constexpr uint32_t kBusyMoves = 264112;      // moves 4, 5, 7 to 10 and 18

float Bearing(Match& m, const Vec3& from, const Vec3& to) {
  if (to.z == from.z && to.x == from.x) return 0.0f;
  float radians = m.Atan2(to.x - from.x, to.z - from.z);
  if (0.0f > radians) radians += 6.2831854820251465f;
  return radians * 57.2957763671875f;
}

float Squared(const Vec3& a, const Vec3& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return dz * dz + dx * dx;
}

// The keeper is caught up in a move with the ball before him: is it the man's to take off him? `go` only when he is right by him.
bool PastTheKeeper(Match& m, const Numbers& n, uint32_t keeper) {
  const Move doing = m.DoingOf(keeper);
  int16_t tick = int16_t(doing.ticks_left >= 0 ? doing.ticks_left : 0);
  m.ReadRecord(keeper);
  m.Motions(keeper);
  bool caught = (doing.move >= 56 && doing.move <= 58) || doing.move == 60 || doing.move == 61;
  const Vec3 k = m.KeeperPlace(), me = m.MyPlace(), ball = m.BallNow();
  if (m.BallOffKeeper(ball, k) > n.keeper_turned_deg && Squared(ball, k) > n.keeper_at_ball_m2) caught = false;
  if (!caught) return false;
  for (; tick < n.look_ticks; tick = int16_t(tick + n.look_step)) {
    bool stop = false;
    if (m.LookCrosses(tick, k, me, ball, n.paths_cross_margin, stop)) break;
    if (stop) return false;
  }
  if (!(n.at_the_keeper_m2 > Squared(k, me))) return false;
  const float to_me = Bearing(m, k, me);
  const float to_ball = Bearing(m, k, m.BallNow());
  if (!(n.in_his_line_deg > std::fabs(m.AngleBetween(to_me, to_ball)))) return false;
  m.Note64680();
  return true;
}

}  // namespace

bool GoesForTheBall(Match& m, const Numbers& n, uint32_t man) {
  const int side = man >= kTeam && man < kPlayers ? 1 : 0;
  const uint32_t now = m.Tick();
  if (now != m.LastEvent().at_tick) m.LastEvent();  // PES asks twice
  if (!m.InPlayKind()) return false;
  if (m.ManOfEvent() == man) return true;
  const uint32_t holder = m.BallHolder();
  if (holder < kPlayers && holder != man) return false;
  const uint32_t kind = uint32_t(m.LastEvent().kind);
  if (kind <= 14 && (kKindsLeftAlone >> kind & 1)) return false;

  const int other = side < 2 ? side ^ 1 : 0;
  const uint32_t keeper = m.Keeper(other);
  if (keeper < kPlayers && PastTheKeeper(m, n, keeper)) return true;

  const uint32_t tick = m.Tick();
  const uint32_t since = tick - m.LastEvent().at_tick;
  if (since <= (m.SecondOfTicks() >> 1)) return false;
  if (man != m.SideMan78()) {
    if (m.BallHeight() > n.high_ball_m) return false;
    const float limit = m.BallHeight() > n.bouncing_m ? n.reach_bouncing_ball : n.reach_low_ball;
    if (m.Reach(man) >= limit) return false;
  }

  bool first_of_side = false;
  for (uint32_t k = 0; k < kTeam; ++k) {
    const int32_t mate = m.RankedMan(side, k);
    if (mate == int32_t(man)) {
      if (k == 0) first_of_side = true;
      continue;
    }
    if (uint32_t(mate) >= kPlayers || !m.OnPitch(uint32_t(mate))) return false;
    bool passed_over = false;
    for (int which = 0; which < 3 && !passed_over; ++which) passed_over = m.Masked(side, which, uint32_t(mate));
    if (passed_over) continue;
    const float his_reach = m.Reach(uint32_t(mate));
    if (!(his_reach - m.Reach(man) > n.others_margin)) return false;

    const int32_t opponent = m.OtherRankedMan(side);
    float theirs = m.OtherRankedSquared(side);
    const float mine_from_rank = m.RankedSquaredFrom(man);
    const bool moving = m.MovingNot62(uint32_t(opponent));
    if (uint32_t(opponent) == m.Keeper(side < 2 ? side ^ 1 : 0) && moving) theirs = m.OtherSecondSquared(side);
    if (!(n.facing_own_point_deg > m.TurnedFromPoint())) return false;

    const float height = m.BallHeight();
    const uint32_t taker = m.SideMan78();
    if (height > n.off_the_ground_m && man != taker) continue;
    if (taker < kPlayers && man != taker) {
      if (m.RecordNote20(taker) != 0) continue;
      const uint32_t move = uint32_t(m.DoingOf(taker).move);
      if (move <= 18 && (kBusyMoves >> move & 1)) continue;
    }

    // Here the walk down the side ends.
    if (!first_of_side) return false;
    const float nearest = std::sqrt(m.NearestOfOtherList(!(man >= kTeam && man < kPlayers)));
    const float mine = std::sqrt(man < kPlayers ? m.RankedOwnSquared(man) : 0.0f);
    if (!(n.high_ball_m > m.BallObjectHeight()) && !m.BallFlag80()) {
      const bool much_nearer = theirs - mine_from_rank > n.much_nearer_m2;
      if (!much_nearer) return false;
      return n.near_enough_m2 > mine_from_rank || man == taker;
    }
    return nearest > mine + n.nearer_by_m || !(n.right_there_m <= mine);
  }
  return false;
}

}  // namespace pes::go_for_ball
