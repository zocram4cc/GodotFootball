// The rules of the two searches that need nothing but their inputs.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::chance_worth {

// The lanes looked at: `reach` to each side of the man's own.
struct Lanes {
  uint8_t first, last;
};
inline Lanes LanesAround(uint8_t own, uint8_t reach) {
  const uint8_t first = own < reach ? 0 : uint8_t(own - reach), last = uint8_t(own + reach);  // a byte, as PES adds it
  return {first, int(last) > kNumbers.last_lane ? uint8_t(kNumbers.last_lane) : last};
}

// The worthiest lane; of two alike, the one nearer across to where he is.
struct Best {
  bool any = false;
  uint8_t lane = 0, worth = 0;
  float nearest_m = kNumbers.nearest_start_m;

  void Take(uint8_t of, uint8_t its_worth, float across_m) {
    any = true;
    if (its_worth < worth || (its_worth == worth && !(nearest_m > across_m))) return;
    lane = of, worth = its_worth, nearest_m = across_m;
  }
};

// Is the way to the place within what he faces? Both angles in degrees.
inline bool Faces(float facing, float bearing) {
  const auto turn = [](float a) { return 0.0f > a ? a + 360.0f : a >= 360.0f ? a - 360.0f : a; };
  float between = turn(bearing) - turn(facing);
  if (std::fabs(between) > 180.0f) between -= (0.0f > between ? -1.0f : 1.0f) * 360.0f;
  return !(std::fabs(between) > kNumbers.facing_within_deg);
}

inline float Side(float v) { return 0.0f > v ? -1.0f : 1.0f; }

}  // namespace pes::chance_worth
