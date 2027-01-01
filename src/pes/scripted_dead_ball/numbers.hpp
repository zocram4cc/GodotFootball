// The numbers of the dead ball's script question (PES 0x1409246A0).
#pragma once

#include <cstdint>

namespace pes::scripted_dead_ball {

struct Numbers {
  int action_scripted = 20;                 // 140A73E40 of his 140A489A0 object (OPEN)
  float clip_target_within = 10.f;          // what 1404583B0 answers (OPEN unit)
  float walk_per_s = 0.69444442f;           // m/s over ticks per second, handed to 140A6C6D0 (2.5 km/h)
  float side_soon_s = 2.f;                  // analysis +0x24844 of his side under this long
  int restart_kind_7 = 7;                   // match +0x1554 (OPEN which)
  float slow_ball = 20.f;                   // what 14042D470 answers of the ball's speed (INF km/h)
  float at_the_ball_m = 1.f, near_m = 5.f, near_outside_m = 3.f, high_ball_m = 1.f, fast_ball = 10.f;
  int clip_a = 79, clip_b = 74;             // OPEN which motions
  int free_for_s = 2, scripted_again_s = 5;  // the count once he was let go, and after it ran out
  float by_his_target_m = 2.f;              // of the action object's +0x12B0
  float half_turn = 180.f, turn = 360.f, facing_within = 22.5f;  // degrees
  float loose_at_least = 1.f;               // 14044E0D0's answer (OPEN)
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::scripted_dead_ball
