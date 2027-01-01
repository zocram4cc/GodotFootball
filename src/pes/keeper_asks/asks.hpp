// Three questions asked about the goalkeeper, in PES's order. No address of PES's in it.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::keeper_asks {

inline constexpr uint32_t kPlayersCount = 22, kLookAhead = 250;

// (0x140590AE0) The last event was a high ball near him, and it lands 1 to 2 m from him, in front.
template <typename He>
bool AHighBallDropsBeforeHim(He& he, const Numbers& n = kPes) {
  const auto event = he.LastEventPoint();
  if (!(n.high_from_m <= event.y)) return false;
  he.Look();
  if (!(he.SquaredFromHim(event) <= n.looked_at_within_squared_m2)) return false;
  const float ball_speed = he.BallSpeed();  // metres a tick (INF)
  const float rate = he.TicksPerSecondAsNumber();
  const float kmh = rate * n.seconds_in_a_minute * n.seconds_in_a_minute / n.metres_in_a_km * ball_speed;
  if (n.fast_from_kmh > kmh) return false;
  for (uint32_t t = 0; t < kLookAhead; ++t) {
    const auto& ball = he.BallAt(t);
    if (!(n.on_the_ground_m > ball.y)) continue;
    const float squared = he.SquaredFromHim(ball);
    if (squared > n.lands_to_squared_m2 || n.lands_from_squared_m2 > squared) return false;
    return !(he.OffHisFacing() > n.in_front_deg);
  }
  return false;
}

// (0x1405083A0) The man first at the ball (of either side) will meet it high, or no later than his own hands could.
template <typename He>
bool AHighBallIsMetSoon(He& he, const Numbers& n = kPes) {
  const uint8_t closing = he.UnknownOfHisTurn();
  const uint32_t hands = he.TicksOfHisHands();
  float ticks = n.nobody_ticks;
  uint32_t man = he.FirstOfTheOtherSide();
  if (man < kPlayersCount) ticks = he.TicksNotedFor(man);
  const uint32_t mate = he.FirstOfHisSide();
  if (mate < kPlayersCount) {
    const float his = he.TicksNotedFor(mate);
    if (ticks > his) {
      ticks = his;
      man = mate;
    }
  }
  if (man >= kPlayersCount) return false;
  const float high = he.HeightWhereHeMeetsIt(man);
  const float ratio = float(he.HeightCm(man)) / n.usual_height_cm;
  constexpr int kLow = 6, kHigh = 7;
  const float low_reach = he.Reach(kLow, ratio);
  const float middle = (he.Reach(kHigh, ratio) + low_reach) * 0.5f;
  if (!(high <= middle)) return true;
  const float latest = float(uint64_t(uint32_t(he.TicksPerSecond()))) * n.late_by_s + float(uint64_t(hands));
  return !(ticks > latest) && closing != 0;
}

// (0x1421153C0) A ball one of his own side has near his goal comes to him: the keeper need not go for it. `holder` is that man.
template <typename He>
bool HisOwnManBringsItToHim(He& he, uint32_t holder, const Numbers& n = kPes) {
  he.LookAtHisGoal();
  if (!(he.BallFromHisGoal() <= n.ball_near_goal_m)) return false;
  if (he.HasAPlaceNearTheBall() && he.SquaredInThatPlace() > n.near_him_squared_m2) return false;
  const float mine = he.TicksToTheShot(he.Me());
  const float theirs = he.TicksToTheShot(holder);
  if (theirs > he.TicksPerSecondAsNumber() * n.mate_later_s + mine) return false;
  if (!(he.BallOffHisWay() <= n.runs_at_him_deg)) return false;
  return he.HisGoalBearingOffGoalward() <= n.faces_out_deg;
}

}  // namespace pes::keeper_asks
