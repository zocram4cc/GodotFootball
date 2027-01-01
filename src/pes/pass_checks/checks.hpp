// Three questions other thoughts ask about a pass. `He` answers about the match (pes_adapter.cpp).
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::pass_checks {

inline constexpr uint32_t kNobody = 255;
inline constexpr uint32_t kTeam = 11, kEveryone = 22;

// --- the mate of a long ball (0x142128A20) ---
// Of those who pass PES's tests: the first, then whoever is more than 10 m higher up than the choice, or about as high and
// clearly better in one attribute.
template <class He>
uint32_t LongBallMate(He& he, const LongBallNumbers& n, bool also_the_second_test) {
  uint32_t best = kNobody;
  for (uint32_t mate = he.Side() * kTeam; mate != he.Side() * kTeam + kTeam; ++mate) {
    if (mate >= kEveryone) continue;
    if (!he.PassesTheTests(mate)) continue;
    if (also_the_second_test && !he.PassesTheSecondTest(mate)) continue;
    he.FindHim(mate);
    if (best >= kEveryone) {
      best = mate;
      continue;
    }
    const float higher = he.HigherThan(mate, best);
    if (higher > n.higher) {
      best = mate;
      continue;
    }
    if (!(n.level > std::fabs(higher))) continue;
    const int his = he.Attribute(mate, n.attribute);
    if (his - he.Attribute(best, n.attribute) > n.attribute_better) best = mate;
  }
  return best;
}

// --- how to give it to a mate (0x142124FC0) ---
enum How : int { kToHisFeet = 0, kInTheAir = 1, kIntoHisRun = 3 };

template <class He>
int HowToGiveIt(He& he, const HowNumbers& n, uint32_t mate) {
  if (mate >= kEveryone || he.Me() == mate) return kToHisFeet;
  he.LookAt(mate);
  const float squared = he.SquaredDistanceFromTheBall();
  if (squared > n.always_in_the_air_squared) return kInTheAir;
  if (he.HisSpeed() > n.running_kmh) {
    if (n.forward_deg > he.HisRunOffTheAttack(n.moving_mps)) return kIntoHisRun;
  }
  if (!(squared > n.far_squared)) return kToHisFeet;
  return he.OpennessToHisFeet(mate) <= n.shut ? kInTheAir : kToHisFeet;
}

// --- is the pass too awkward to kick (0x14063E3A0) ---
// True: the computer does not pass to him from how it stands, because it would have to turn too far.
template <class He>
bool IsTooAwkwardToKick(He& he, const AwkwardNumbers& n, int how) {
  he.LookAtThem();
  uint32_t ticks = he.TicksPerSecond();
  if (how == 3)
    ticks = ticks * 2u / 3u;
  else if (how != 2)
    ticks = ticks / 3u;
  float direction = 0.f;
  const float squared = he.AimWhereHeWillBe(ticks, direction);

  float turn = direction - he.Facing();
  if (std::fabs(turn) > 180.f) turn -= (0.f <= turn ? 1.f : -1.f) * 360.f;
  turn = std::fabs(turn);
  const uint32_t opponent = he.NearestOpponent();

  if (!he.IsAskedHere()) return false;
  // An opponent close by on the side of the pass: no veto from here.
  if (opponent < kEveryone && n.opponent_near_squared > he.SquaredDistanceTo(opponent)) {
    if (n.opponent_side_deg > he.OffTheLine(direction, opponent)) return false;
  }
  if (he.Room() <= 0) return false;
  if (he.SomethingIsInTheWay(direction, n)) return false;
  if (n.near_squared > squared && n.near_turn_deg > turn) return false;
  if (n.middle_squared > squared && n.middle_turn_deg > turn) {
    if (n.slow_ball > he.BallSpeedSoon(n.sixth)) return false;
  }
  const uint8_t value = he.MyAttribute(how == 0 || how == 3 ? n.attribute_low : n.attribute_high);
  float skill = 0.f;  // 0 to 100
  if (!(n.skill_from >= float(value))) skill = float(value) >= n.skill_full ? 1.f : (float(value) - n.skill_from) / n.skill_span;
  skill *= 100.f;

  if (turn > skill * n.turn_skill / 100.f + n.turn_always_deg) return true;
  if (n.near_squared > squared) return turn > skill * n.close_skill / 100.f + n.close_turn_deg;
  return turn > skill * n.far_skill / 100.f + n.far_turn_deg;
}

}  // namespace pes::pass_checks
