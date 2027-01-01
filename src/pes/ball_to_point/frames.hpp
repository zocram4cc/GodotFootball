// 0x140A4D350: how many frames until the ball is as far from where it is now as a point is.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::ball_to_point {

// Ball: In(frame) -> {x, y, z}; NotedFrame() (0x140A6CEF0, OPEN: a frame of its course, 0 none); Standing(); OffHeading(point) in degrees.
template <class Ball, class Point>
int Frames(const Numbers& n, Ball& ball, const Point& point) {
  const auto square = [](const auto& a, const auto& b) {
    const float x = a.x - b.x, z = a.z - b.z;
    return z * z + x * x;
  };
  const auto travelled = [&](int frame) {
    const auto& then = ball.In(frame);
    const auto& now = ball.In(0);
    return square(now, then);
  };
  int end = n.last_frame;
  float whole = travelled(end);
  const float wanted = square(ball.In(0), point);
  // Beyond where it is at the last frame: the noted frame counts if the ball is further out then.
  if (wanted > whole && ball.NotedFrame() != 0) {
    const float noted = travelled(ball.NotedFrame());
    if (noted > wanted) {
      whole = noted;
      end = ball.NotedFrame();
    }
  }
  if (wanted == whole && ball.Standing()) return 0;
  if (ball.OffHeading(point) > n.turned_away_deg || !(whole > wanted)) return end;

  int from = 0, to = end;
  do {
    const int middle = from + (to - from) / 2;
    if (travelled(middle) > wanted)
      to = middle;
    else
      from = middle;
  } while (int(std::fabs(float(from - to))) >= n.coarse_frames);
  for (int frame = from; frame <= to; ++frame)
    if (travelled(frame) >= wanted) return frame;
  return 0;
}

}  // namespace pes::ball_to_point
