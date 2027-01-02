// Has he to deal with this ball (0x140583EB0)? Yes when it is behind him, fast, or an opponent is soon there. Also says in two
// bytes why the caller may treat it differently. `He` answers about the match (pes_adapter.cpp).
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::ball_to_deal_with {

struct Spot {
  float x, y, z;
};

template <class He>
float Bearing(He& he, float dx, float dz) {
  float bearing = he.Atan2(dx, dz);
  if (0.f > bearing) bearing += 6.2831855f;
  return bearing * 57.295776f;
}

template <class He>
bool MustHe(He& he, const Numbers& n, const Spot& spot, float seconds) {
  he.LookAtTheBall();
  const Spot& ball = he.BallThen();
  const float a_frame = he.SpeedThen();
  const float speed = he.FramesASecond() * 60.f * 60.f / 1000.f * a_frame;  // km/h
  float to_ball = 0.f;
  if (!(ball.z == spot.z && ball.x == spot.x)) to_ball = Bearing(he, ball.x - spot.x, ball.z - spot.z);
  const float off_facing = he.Apart(to_ball, he.Facing());
  if (off_facing > n.behind_deg && he.Touches() > n.no_touches) {
    he.SayRightAway();
    return true;
  }

  he.LookAtTheField();
  if (he.Touches() > n.no_touches) {
    const float side = spot.z > ball.z ? -he.PostAcross() : he.PostAcross();
    const float x = he.OtherSidesSpotX();
    float to_goal = 0.f;
    if (!(side == spot.z && x == spot.x)) to_goal = Bearing(he, x - spot.x, side - spot.z);
    if (n.at_the_goal_deg > he.Apart(to_ball, to_goal)) {
      he.SayRightAway();
      return true;
    }
  }

  if (0.f > he.HeightChange() && n.bar_near_m > std::fabs(std::fabs(ball.x) - he.HalfLength())) {
    const float bar = he.OverTheBar() + he.BarHeight();
    if (ball.y > bar && bar + n.bar_near_m > ball.y && he.PostAcross() > std::fabs(ball.z)) return false;
  }

  float to_the_ball = he.FromTheBall() + 180.f;
  if (0.f <= to_the_ball) {
    if (!(to_the_ball < 360.f)) to_the_ball += -360.f;
  } else {
    to_the_ball += 360.f;
  }
  const float facing_off = he.Apart(he.Facing(), to_the_ball);
  he.LookAtTheScene();
  he.SaySecond();
  if (facing_off > n.facing_off_deg && he.Apart(to_the_ball, to_ball) > n.from_behind_deg) {
    const Spot& later = he.BallAfterSeconds(seconds * n.reach_factor);
    const float dz = spot.z - later.z, dx = spot.x - later.x;
    if (n.near_spot_squared > dz * dz + dx * dx) return false;
  }
  if (off_facing > n.far_round_deg) {
    if (!(off_facing > n.right_round_deg)) return false;
    if (!(n.straight_deg > facing_off)) return false;
  }
  if (!(n.fast_kmh > speed)) return true;

  const float flight = he.BallFlightBearing();
  float their_frames;
  if (n.towards_end_deg > he.Apart(flight, he.WayOutOfHisEnd())) {
    their_frames = he.TheirFrames();
  } else {
    if (!(n.rolling_kmh > speed)) return true;
    const float mine = he.MyFrames();
    their_frames = he.TheirFrames();
    if (!(their_frames > he.FramesASecond() * n.reach_slack_s + mine)) return true;
  }
  const float limit = he.IsCommitted() ? n.busy_s : n.free_s;
  return !(their_frames >= he.FramesASecond() * limit);
}

}  // namespace pes::ball_to_deal_with
