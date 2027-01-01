// Every number of "is the way to where the ball is meant to go his" (PES's 0x140607E00). Values are PES2021.exe's.
#pragma once

namespace pes::way_to_target {

struct Numbers {
  float short_of_it_m = 4;        // handed to 0x140A4C720 (INF)
  float off_attack_deg = 80;      // the target lies no further than this off his side's way of attack
  float aside_m = 6.5f;           // the place looked at: so far across the pitch beyond the target
  float cone_deg = 40, cone_m = 12, unknown_1 = 1;   // handed to 0x140A4E720
  float far_m = 60;                                  // handed to 0x140A4FEA0, with cone_m
};

inline constexpr Numbers kPes{};

}  // namespace pes::way_to_target
