// Every number of "is he there before them?". The values are PES 2021's. Metres and degrees.
#pragma once

namespace pes::first_to_place {

struct Numbers {
  int asked_below = 64;          // a count PES hands in; from this on the answer is no (OPEN what it counts)
  float along = 10;              // the place at most so far from him along the pitch
  float off_the_attack = 65;     // farther off the way of the attack than this,
  float across_then = 3;         // the place at most so far across
  float within_squared = 225;    // 15 m
  float opponents_cone = 90;     // opponents so near the way to the place are looked at
};

inline constexpr Numbers kPes{};

}  // namespace pes::first_to_place
