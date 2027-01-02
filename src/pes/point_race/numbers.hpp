// The numbers of the race to a point. PES's own values. Seconds and metres.
#pragma once

namespace pes::point_race {

struct Numbers {
  float look_ahead = 0.4f;              // s: where each will be, and the lead in the race that counts as all
  float grace = 0.2f;                   // s added to the man's lead
  float close_x = 1.2f, close_z = 3.5f;  // m: the two nearly on the same spot
  float close_grace = 0.3f;             // s added then
  float start_squared = 100000;         // m2: farther than anyone
};
inline constexpr Numbers kPes;

}  // namespace pes::point_race
