// The numbers of 0x140695310 (degrees unless said).
#pragma once

namespace pes::run_side_turn {

struct Numbers {
  float walk_per_s = 0.69444442f;  // m over one second, handed to 0x140A6C6D0 divided by the ticks of a second
  float limit_seconds = 22.5f, limit_of = 100.f, limit_share = 0.9f;  // he has to move at least 100 / (ticks * 22.5) * 0.9
  float radians_turn = 6.28318548f, degrees_per_radian = 57.295776f;
  float veering = 35.f;            // off his side's heading
  float mate_along = 22.f;         // the mate's way this near the heading flips the side
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::run_side_turn
