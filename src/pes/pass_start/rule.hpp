// Where a pass from one man to another starts: the ball's spot, which way he goes, how fast (0x1405B94F0).
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::pass_start {

struct Spot {
  float x, y, z;
};

struct Start {
  uint32_t from, to;
  Spot ball;
  float course;
  Spot velocity;
  float speed, delay, delay_again, reach, unknown_34, wait;
  uint8_t handed_in, goes_as_faced, unknown_3E[2];
};
static_assert(sizeof(Start) == 0x40);

// `He` answers about the man the pass starts from.
template <class He>
void Fill(He& he, const Numbers& n, Start& start, float delay, float wait, uint8_t handed_in) {
  float start_delay, start_wait;
  if (he.HasTheBall()) {
    if (!he.IsTheBallAheadOfHim())
      start.ball = he.BallOfTheAnalysis();
    else
      start.ball = he.AheadOfHim(he.TicksPerSecond() / n.sixth);
    start.course = he.ActionIsTurning() ? he.Facing() : he.BallBearing();
    start_delay = delay + n.owner_delay_more;
    start_wait = he.TeamFlag() ? n.owner_wait_flagged : n.owner_wait;
  } else if (he.IsNext() && he.TeamFlag() && he.AMateOfTheReceiverHasTheBall()) {
    start.ball = he.BallOfTheAnalysis();
    start.course = he.BallBearing();
    start_delay = delay + n.mate_ball_delay_more;
    start_wait = wait + n.mate_ball_wait_more;
  } else {
    start.ball = he.Place();
    start_wait = he.TeamFlag() && he.IsNext() ? wait + n.next_wait_more : 0.f;
    if (he.ActionIsTurning())
      start.course = he.Facing();
    else if (he.HasAMotion())
      start.course = he.ActionCourse();
    start_delay = delay;
  }
  start.ball.y = 0.f;
  if (!he.HasAMotion())
    start.velocity = {0.f, 0.f, 0.f};
  else
    start.velocity = he.Velocity(n.moving_mps);
  const float squared = start.velocity.z * start.velocity.z + start.velocity.x * start.velocity.x;
  if (!(squared >= n.still_squared)) {
    start.speed = 0.f;
    start.goes_as_faced = 1;
    start.reach = 0.f;
  } else {
    start.speed = std::sqrt(squared);
    start.goes_as_faced = he.ActionGoesAsFaced();
    start.reach = he.FramesASecond() * n.ahead_s * start.speed;
  }
  start.delay = start_delay;
  start.delay_again = start_delay;
  start.wait = start_wait;
  start.handed_in = handed_in;
  start.unknown_34 = 0.f;
}

}  // namespace pes::pass_start
