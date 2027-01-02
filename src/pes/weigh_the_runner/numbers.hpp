// Every number of the weight PES's 0x140596AA0 gives a man. Values are PES2021.exe's.
#pragma once

namespace pes::weigh_the_runner {

struct Numbers {
  float line_slack_m = -5;                    // handed to 0x140A4C9A0 (INF)
  float near_m = 7, far_m = 17, ramp_m = 10;  // from their number of the analysis: nothing under 7 m, all over 17 m
  float worth = 2;                            // what "all" adds
  int unknown_3 = 3;                          // handed to 0x140A64030
  float less = 0.5f;                          // when neither of two counts of his side (0x140A50250, 1 and 2) has anyone
};

inline constexpr Numbers kPes{};

}  // namespace pes::weigh_the_runner
