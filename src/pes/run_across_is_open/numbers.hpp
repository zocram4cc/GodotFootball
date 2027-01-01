// Every number of "is the way across his to run" (PES's 0x1405AC6A0). Values are PES2021.exe's.
#pragma once

namespace pes::run_across_is_open {

struct Numbers {
  float ahead_s = 0.4f, rounding = 0.5f;      // where the man on the other end will be across the pitch
  float near_across_m = 10, near_record_m = 15, very_near_m = 4;
  float level_slack_m = -7;                   // handed to 0x140A4C720: men no further behind him than this
  float beside_m = 12;
  float unknown_4 = 4;                        // of 0x140A4E250
  float cone_deg = 90, cone_m = 8;            // of 0x140A4E720
};

inline constexpr Numbers kPes{};

}  // namespace pes::run_across_is_open
