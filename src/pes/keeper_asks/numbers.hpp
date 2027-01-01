// Every number of three questions of the goalkeeper's (PES's 0x140590AE0, 0x1405083A0, 0x1421153C0). Values are PES2021.exe's.
#pragma once

namespace pes::keeper_asks {

struct Numbers {
  // A high ball that drops in front of him.
  float high_from_m = 1, looked_at_within_squared_m2 = 100;   // it was played from 1 m up, towards a point 10 m round him
  float fast_from_kmh = 30, seconds_in_a_minute = 60, metres_in_a_km = 1000;
  float on_the_ground_m = 0.118685931f;                       // lower than this it has landed
  float lands_from_squared_m2 = 1, lands_to_squared_m2 = 4;   // 1 to 2 m from him
  float in_front_deg = 80;
  // A man who is about to meet a high ball.
  float nobody_ticks = 1000, usual_height_cm = 180;
  float late_by_s = 0.4f;                                     // he is later than the keeper's hands by no more than this
  // A ball one of his own men has.
  float ball_near_goal_m = 14, near_him_squared_m2 = 90.25f;  // 9.5 m
  float mate_later_s = 0.4f, runs_at_him_deg = 30, faces_out_deg = 10;
};

inline constexpr Numbers kPes{};

}  // namespace pes::keeper_asks
