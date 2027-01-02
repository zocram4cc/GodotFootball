// Has the man with or at the ball simply to get rid of it (0x140699960)? Yes when he is pressed, near a corner flag, with
// the ball going into his own goal, and the like. `He` answers about the match (pes_adapter.cpp).
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::get_rid_of_it {

inline constexpr uint32_t kEveryone = 22;

struct Pressing {
  uint8_t close = 0;    // opponents near him and facing the ball
  uint8_t running = 0;  // opponents running at it
};

// The opponents, nearest the ball first.
template <class He>
Pressing HowPressed(He& he, const Numbers& n) {
  Pressing pressing;
  for (int i = 0; i < 11; ++i) {
    const uint32_t man = he.OpponentByTheBall(i);
    const float distance = he.HisDistanceToTheBall(i);
    if (man >= kEveryone || !he.IsPlaying(man)) continue;
    he.LookAtOpponent(man);
    if (he.OpponentIsOutOfIt()) continue;
    if (distance > n.down_within_m && he.OpponentIsInTheOtherState()) continue;
    if (n.at_his_back_within_m > distance && he.AngleBehind(man) > n.at_his_back_deg) continue;

    const float mine = he.MyDistanceToTheBall();
    const float first = he.FirstRing();
    const float mine_held = mine > first ? first : (0.f > mine ? 0.f : mine);
    const float left = distance - mine_held;
    const float to_ball = he.OpponentsBearingToTheBall();
    if (he.FirstRing() > left) {  // here and below: PES's side for a value that is not a number
      if (n.facing_deg > he.OpponentFacesOff(to_ball)) ++pressing.close;
    }
    if (he.SecondRing() > left && he.OpponentSpeed() > n.running_kmh) {
      if (n.facing_deg > he.OpponentRunsOff(to_ball, n.moving_mps)) ++pressing.running;
    }
  }
  return pressing;
}

template <class He>
bool Must(He& he, const Numbers& n) {
  he.LookAtHimself();
  if (he.TeamSetting() == n.always_build_up) return true;
  const float height = he.HeightInMetres();
  const float goal_x = he.OwnGoalX();
  const float dz = he.BallZ() - 0.f, dx = he.BallX() - goal_x;
  const float to_goal_squared = dz * dz + dx * dx;
  const float to_goal = he.BearingToOwnGoal();

  he.SortByTheBall();
  if (he.OpponentByTheBall(0) >= kEveryone) return false;
  if (!he.HoldsTheBall() && he.IsAFreeSceneOfHisSide(n)) return false;

  const Pressing pressing = HowPressed(he, n);

  if (!he.MayClearFromHere()) return false;
  if (he.LineForbids(n.line_slack_m)) return false;

  if (!he.HoldsTheBall() && !he.IsRunningOnWithIt(n)) {
    // Nobody to be seen free behind him (or, near his goal, towards it) and three on him: yes.
    float way = he.AttackBearing() + 180.f;
    if (0.f <= way) {
      if (!(way < 360.f)) way -= 360.f;
    } else {
      way += 360.f;
    }
    if (n.goal_near_squared > to_goal_squared) way = to_goal;
    const uint8_t free = he.MatesTheWay(way, n);
    if (float(free) == 0.f && pressing.close > n.crowd) return true;
  }

  he.NoteWhereTheBallIs();
  if (!(n.goal_near_squared > to_goal_squared)) {
    if (!(n.forward_limit_m - he.FieldAt18() > he.BallX() * he.Forward())) return false;
  }
  const bool holds = he.HoldsTheBall();
  if (!holds && pressing.close >= 1) {
    he.LookAtTheBall();
    if (he.BallHeight() > n.ball_low_m) {
      if (he.RealBallHeight() > height * n.chest) return true;
    }
    if (he.IsMeetingIt()) return true;
  }
  if (he.HisActionSaysSo()) return true;

  const float to_corner = he.SquaredDistanceToTheCorner();
  if (n.corner_squared > to_corner) {
    if (pressing.close >= 2) return true;
    if (n.corner_close_squared > to_corner && pressing.close >= 1) return true;
  }
  if (!(n.box_squared > to_goal_squared) && !he.MayClearSoFarOut()) return false;

  if (pressing.close >= 1 || pressing.running >= 2) {
    if (!he.HoldsTheBall() && !he.IsTheManOnTheBall()) return true;
    if (he.HoldsTheBall() && he.HasHeldItOverASecond()) return true;
    he.LookAtTheScene();
    if (he.SceneIsHisSides() && he.SceneSaysGo()) return true;
    if (he.SceneIsThrowLike()) return true;
  }
  if (he.IsMeetingIt() && pressing.running >= 1) {
    if (he.BallHeight() > he.HeightInMetres() + n.over_head_m) return true;
  }
  if (pressing.close >= 2) return true;
  if (he.SceneEntryIsHisSides()) return false;
  if (n.danger > he.Danger()) return true;
  if (he.HoldsTheBall()) return false;

  // Is the ball on its way into his goal within these frames?
  for (uint32_t frame = 1; frame < n.looks_ahead; ++frame)
    if (he.CrossesTheGoalMouth(frame)) return true;
  return false;
}

}  // namespace pes::get_rid_of_it
