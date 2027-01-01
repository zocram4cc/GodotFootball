// Is this the moment to tackle the man (0x140971450, asked by the tackle). Metres, km/h, degrees.
#pragma once

namespace pes::tackle_moment {

struct Numbers {
  float same_way_from = 110, same_way_to = 160;  // degrees between how both face: from behind counts more
  float widest_margin_divisor = 50;
  float facing_the_spot = 20;  // degrees
  float behind_him = 160;      // degrees between how both face
  float near_angle = 20, near = 4;  // 0x14043B8B0 below this: no (OPEN)
  int motion_ends_in = 4;      // frames after its contact
  float he_stands = 3;         // km/h
  float standing_far_squared = 1;  // m²
  float margin = 1.75f;        // m, plus up to 1 as he faces away
  float faces_within = 50;     // degrees
  int reaction = 0x3E;         // 0x141E5D4C0 (OPEN)
};
inline constexpr Numbers kPes{};

}  // namespace pes::tackle_moment
