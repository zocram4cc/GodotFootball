// May he let the ball run on for a mate? Only in the opponents' half short of their last 20 m, with the ball going forward at 40 to
// 60 km/h and room ahead, when an opponent is coming at him who would be first to it, and a mate just ahead of him takes it.
#pragma once

#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::dribble_ways {

using carrier::Vec3;

// the one who gets there first, if he is an opponent running at him faster than the distance asks
template <typename He>
bool IsAnOpponentComingForIt(He& he, const Numbers& n, uint32_t& who) {
  who = he.WhoGetsThere(n.first_reach, n.first_angle, n.first_extra);
  if (!(who <= n.last_player)) return false;
  he.TakeMan(who);
  const float distance = he.NearestDistance();
  float share = 0.f;
  if (0.f < distance) share = distance < n.full_speed_at ? (distance - 0.f) / n.full_speed_at : 1.f;
  const float asked = share * n.speed_asked;
  float wide = 1.f;
  if (!(0.f >= asked)) wide = asked < n.angle_none_from ? (asked - n.angle_none_from) / -n.angle_none_from : 0.f;
  wide = wide * n.angle_widest;
  if (!(he.ManSpeed() > asked)) return false;
  const float off = he.ManRunningOffHim();
  return !(wide < off);
}

// a mate marked for it (by what: OPEN), beside him within 8 m and no farther back than him, but less than 5 m ahead
template <typename He>
bool IsAMateJustAhead(He& he, const Numbers& n) {
  for (int k = 0; k < 11; ++k) {
    const uint32_t mate = he.Mate(k);
    if (!(mate <= n.last_player)) return false;
    if (!he.MateMayTakeIt(k, mate)) continue;
    he.TakeMan(mate);
    const Vec3 me = he.Place(), him = he.ManPlace();
    if (std::fabs(me.z - him.z) > n.mate_across) continue;
    if (!(he.Attack() * me.x <= he.Attack() * him.x)) continue;
    return !(n.mate_along <= std::fabs(him.x - me.x));
  }
  return false;
}

template <typename He>
bool MayHeLetItRun(He& he, const Numbers& n) {
  if (he.SideHasFlag(n.held_back)) return false;
  if (!he.LatestIsOfHisSide(1) || he.LeanAllowed()) return false;
  const float forward = he.Attack() * he.Place().x;
  if (0.f > forward || forward > he.HalfLength() - n.goal_line_margin) return false;
  const float speed = he.BallSpeed();
  if (n.ball_slowest > speed || speed > n.ball_fastest) return false;
  const float going = he.BallDirection();
  if (he.ApartFromAttack(going) > n.along_the_attack) return false;
  if (n.room_ahead > he.RoomAhead(going)) return false;
  if (he.SquaredToThePoint() > n.goal_point_squared) return false;

  uint32_t who = 0;
  if (!IsAnOpponentComingForIt(he, n, who)) return false;
  if (!IsAMateJustAhead(he, n)) return false;
  if (!he.OnlyHeGetsThere(who, n.second_reach, n.second_angle, n.second_extra)) return false;
  he.AnswerLetItRun();
  return true;
}

}  // namespace pes::dribble_ways
