// Every number of the guess of when a man plays the ball (PES's 0x140653480). Values are PES2021.exe's.
#pragma once
#include <cstdint>

namespace pes::play_ticks {

struct Numbers {
  float near_squared_m2 = 196, far_squared_m2 = 676;            // 14 and 26 m from where the ball is meant to go
  float near_s = 0.28f, between_s = 0.35f, far_s = 0.38f;       // the guess for a man at that distance, seconds
  float rounding = 0.5f;
  // The motions (a clip's kind, PES's bytes 0 to 42) whose own contact says it better.
  uint64_t striking_motions = 7015829078784ull;
  int highest_motion = 42;
};

inline constexpr Numbers kPes{};

}  // namespace pes::play_ticks
