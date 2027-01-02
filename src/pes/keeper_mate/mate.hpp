// To whom the goalkeeper passes. `He` answers the questions about the match (pes_adapter.cpp).
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::keeper_mate {

inline constexpr uint32_t kNobody = 255;
inline constexpr uint32_t kTeam = 11, kEveryone = 22;

struct Spot {
  float x, z;
};

// A mate he could give it to: one of his team, not himself, whom the passing view says a ball can reach.
template <class He>
bool IsAMate(He& he, uint32_t mate) {
  return mate < kEveryone && mate != he.Me() && he.CanGetIt(mate);
}

// --- the short pass ---

// Standing out behind the goal line he looks only one way.
template <class He>
bool IsBehindTheGoalLine(He& he, const ShortNumbers& n, Spot from) {
  return std::fabs(from.x) > he.HalfLength() + n.behind_goal_line && he.HalfWidth() - n.inside_touch_line > std::fabs(from.z);
}

// A near mate has his front to the keeper.
template <class He>
bool ShowsForIt(He& he, const ShortNumbers& n, uint32_t mate) {
  if (!(n.facing_checked_within > he.DistanceTo(mate))) return true;
  return !(he.MateFacesAway(mate) >= n.front_deg);
}

// Nor has he to turn far to take it; the keeper who has not got the ball yet does not ask this of the near ones.
template <class He>
bool IsTurnedToTakeIt(He& he, const ShortNumbers& n, uint32_t mate, bool holds) {
  if (!holds && n.free_of_facing > he.DistanceTo(mate)) return true;
  return !(he.TurnedFromThePass(mate) >= (holds ? n.turned_holding_deg : n.turned_deg));
}

template <class He>
bool IsAtAShortDistance(He& he, const ShortNumbers& n, uint32_t mate, Spot from) {
  const Spot then = he.Ahead(mate, n.mate_ahead_third);
  const float dz = from.z - then.z, dx = from.x - then.x;
  const float squared = dz * dz + dx * dx;
  return !(n.nearest_squared > squared) && !(squared > n.farthest_squared);
}

// The first mate of the team's list who passes every test; a later one replaces him only by having the style that is
// taken at once. PES goes on to set the first against each later one and then keeps the first whatever comes out.
template <class He>
uint32_t ShortPassMate(He& he, const ShortNumbers& n) {
  he.NoteTheThought();
  he.LookAtHimself();
  const uint32_t fifth = he.TicksPerSecond() / n.ball_ahead_fifth;
  const Spot ball = he.BallAfter(fifth);
  const bool holds = he.HoldsTheBall();
  const Spot from = holds ? ball : he.Stands();
  const bool behind = IsBehindTheGoalLine(he, n, from);
  const float way_out = behind ? he.BearingOut() : 0.f;

  uint32_t first = kNobody;
  for (uint32_t mate = he.Side() * kTeam; mate - he.Side() * kTeam < kTeam; ++mate) {
    if (!IsAMate(he, mate)) continue;
    he.Take(mate);
    if (!ShowsForIt(he, n, mate) || !IsTurnedToTakeIt(he, n, mate, holds)) continue;
    if (he.Room(mate) < (he.PlayState() == 3 ? n.room_in_play_3 : n.room)) continue;
    if (!IsAtAShortDistance(he, n, mate, from)) continue;
    if (he.Openness(mate) < n.openness) continue;
    if (behind && he.AngleFromTheWayOut(mate, way_out) > n.out_cone_deg) continue;
    if (he.HasStyle(mate, n.style)) return mate;
    if (first >= kEveryone)
      first = mate;
    else
      he.SetAgainstTheFirst(first, mate);
  }
  return first;
}

// --- the long pass ---

inline int SideOfTheField(float z) { return 0.f > z ? -1 : 1; }

// Under the team's tactic: the mate is past a line of the other side and not too far across.
template <class He>
bool IsWhereTheTacticWantsHim(He& he, const LongNumbers& n, uint32_t mate) {
  const float forward = he.Forward();
  if (he.LineOfTheOthers() * forward > forward * he.Where(mate).x) return false;
  return !(std::fabs(he.Place().z - he.Where(mate).z) > (he.FieldSize4() + he.FieldSize4()) * n.across);
}

// Two wide men have to be on the same side of the pitch: no long ball from wing to wing.
template <class He>
bool IsNotWingToWing(He& he, uint32_t mate) {
  const float mine = he.Place().z, his = he.Where(mate).z;
  if (!(std::fabs(mine) > he.Wide()) || !(std::fabs(his) > he.Wide())) return true;
  return SideOfTheField(mine) == SideOfTheField(his);
}

// From far out wide he plays to the same wing, or to a mate inside who is in the other half.
template <class He>
bool IsOpenFromOutWide(He& he, const LongNumbers& n, uint32_t mate) {
  const float mine = he.Place().z, his = he.Where(mate).z;
  if (!(std::fabs(mine) > he.Wide() + n.wide_slack)) return true;
  if (!(he.Wide() > std::fabs(his))) return SideOfTheField(his) == SideOfTheField(mine);
  return he.Forward() * he.Where(mate).x > 0.f;
}

// The first who passes every test, then whoever is more than 5 m higher up than the choice, or about as high and clearly
// taller. The team's named man is taken at once. An urgent pass asks nothing about where he stands.
template <class He>
uint32_t LongPassMate(He& he, const LongNumbers& n, bool urgent) {
  he.NoteTheThought();
  he.LookAtTheMatch();
  const int tactic = he.Tactic(n.team_tactic);

  uint32_t best = kNobody;
  for (uint32_t mate = he.Side() * kTeam; mate < he.Side() * kTeam + kTeam; ++mate) {
    if (!IsAMate(he, mate)) continue;
    he.Take(mate);
    float bearing = he.BearingTo(mate);
    if (!urgent) {
      if (tactic != 0 && !IsWhereTheTacticWantsHim(he, n, mate)) continue;
      if (!IsNotWingToWing(he, mate)) continue;
    }
    if (he.AngleFromTheAttack(bearing) > n.cone_deg) continue;
    if (!IsOpenFromOutWide(he, n, mate)) continue;
    if (n.nearest_squared > he.SquaredDistanceTo(mate)) continue;
    if (0.f <= bearing) {
      if (!(bearing < 360.f)) bearing -= 360.f;
    } else {
      bearing += 360.f;
    }
    if (!he.LaneIsClear(bearing, n)) continue;
    if (mate == he.NamedMan()) return mate;
    if (best >= kEveryone) {
      best = mate;
      continue;
    }
    const float forward = he.Forward();
    const float higher = forward * he.Where(mate).x - he.HowFarUp(best, forward);
    if (higher > n.higher) {
      best = mate;
      continue;
    }
    // PES asks both for their places again, and whether he is more than 10 m higher, which after the 5 m above he never is.
    const float his_again = he.HowFarUp(mate, forward);
    const float apart = his_again - he.HowFarUp(best, forward);
    if (!(n.level > std::fabs(apart))) continue;
    const int his = he.Attribute(best, n.attribute);
    if (he.Attribute(mate, n.attribute) - his > n.attribute_better) best = mate;
  }
  return best;
}

}  // namespace pes::keeper_mate
