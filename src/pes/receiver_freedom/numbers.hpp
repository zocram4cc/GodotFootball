// Every number of how free a place is of the defenders about it (0x142139080). The values are PES 2021's. Metres and degrees.
#pragma once

namespace pes::receiver_freedom {

struct Numbers {
  float origin_farthest_squared = 2500;  // 50 m: a place farther from the list's origin is worth nothing
  float wide_enough = 50;                // the two points of the list seen from the place this far apart count fully
  float distance_part_squared = 2500;    // a defender's distance part grows to one over 50 m
  float distance_power = 3;
  float cone_full = 90;                  // the cone of a defender right at the place
  float cone_least = 10, cone_least_flagged = 15;
  float weight = 0.2f, weight_flagged = 0.4f;
  float answer_power = 2.5f;
  float fades_from_squared = 625, fades_over = 1875;  // from 25 m on the answer is capped, to nothing at 50 m
};

inline constexpr Numbers kPes{};

}  // namespace pes::receiver_freedom
