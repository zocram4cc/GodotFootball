#pragma once

#include <cstdint>

namespace pes::cross_run_how {

struct Numbers {
  uint32_t set_role = 38;      // of the team's word for him (+0xA2A0): then his plan's byte decides, if it says 0 or 2
  float apart_squared = 100.f;  // m^2: a forced wide run ignores mates within 10 m
  float wider_m = 3.f;          // m outside the penalty area's side a mate may be and still count
  float level_m = 12.f;         // m: a mate this near in depth
};

}  // namespace pes::cross_run_how
