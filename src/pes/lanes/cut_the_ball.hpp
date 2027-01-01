// Whether an opponent can cut a ball played from where it is to a place, meant for one of ours.
// The answer is not a time: it is how far the opponent stands off the ball's way (m), or -1 when he cannot cut it.
// He cannot when he is behind the ball, or when he is both further from the ball than the place and further from the place than our man,
// or when our man stands between him and the way, or when he is too far off the way for the time the ball takes to reach his side.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::lanes {

inline constexpr float kCannot = -1.0f;

// Places are {x, y, z}, m. W answers from PES: bearing_to_man(), bearing_to_place() (degrees, from the ball), ticks_per_second(),
// ball_speed() (m/s).
template <typename W>
float OffTheWay(W& w, const float* ball, const float* place, const float* man, const float* opponent, bool mind_our_man,
                const Numbers& n = kNumbers) {
  const float ball_x = ball[0], ball_z = ball[2];
  float way_x = place[0] - ball_x, way_z = place[2] - ball_z;
  const float length = std::sqrt(way_z * way_z + way_x * way_x);
  if (length != 0.0f) way_x /= length, way_z /= length;  // and when the length is not a number
  const float across_x = -way_z;
  const float his_x = opponent[0], his_z = opponent[2];
  const float ball_along = -(ball_z * way_z + ball_x * way_x);
  const float ball_across = -(ball_z * way_x + across_x * ball_x);
  const float his_across = across_x * his_x + his_z * way_x + ball_across;
  const float his_along = his_z * way_z + his_x * way_x + ball_along;
  if (0.0f > his_along && std::fabs(his_along) > n.behind_the_ball_m) return kCannot;
  if (mind_our_man) {
    const float his_from_ball = (his_z - ball_z) * (his_z - ball_z) + (his_x - ball_x) * (his_x - ball_x);
    const float place_from_ball = (ball_z - place[2]) * (ball_z - place[2]) + (ball_x - place[0]) * (ball_x - place[0]);
    if (his_from_ball > place_from_ball) {
      const float his_from_place = (place[2] - his_z) * (place[2] - his_z) + (place[0] - his_x) * (place[0] - his_x);
      const float ours_from_place = (place[2] - man[2]) * (place[2] - man[2]) + (place[0] - man[0]) * (place[0] - man[0]);
      if (!(his_from_place <= ours_from_place)) return kCannot;
    }
    const float our_across = man[2] * way_x + across_x * man[0] + ball_across;
    const float our_along = man[2] * way_z + man[0] * way_x + ball_along;
    const float to_man = w.bearing_to_man();
    float apart = w.bearing_to_place() - to_man;
    if (std::fabs(apart) > n.turned_back_degrees) apart -= (0.0f > apart ? -1.0f : 1.0f) * n.full_circle_degrees;
    if ((n.same_bearing_degrees > std::fabs(apart) || !(n.man_near_way_m <= our_across)) && !(his_along <= our_along)) {
      if (n.beside_our_man_m > std::fabs(his_across - our_across)) return kCannot;
      if (std::fabs(his_across) > std::fabs(our_across)) return kCannot;
    }
  }
  const float seconds = his_along / w.ball_speed();
  float per_second = n.run_scale / (w.ticks_per_second() * n.run_pace);
  const float ticks = w.ticks_per_second();
  per_second *= seconds;
  const float covers = ticks * per_second + n.body_m;
  const float off = std::fabs(his_across);
  if (off > n.surely_cuts_m && off > covers) return kCannot;
  return off;
}

}  // namespace pes::lanes
