// The numbers of whether a man can be where the ball's way crosses his (0x14061ECE0), read from PES's program.
#pragma once
#include <cstdint>

namespace pes::reach_the_ball {

struct Numbers {
  int32_t rule_code = 972;     // of 0x140A62D90: with it, a man whose note (team+0x8828) is 2 is out (OPEN)
  int32_t rule_note = 2;
  int32_t pass_kind = 5;       // what 0x140A3E190 hands out must be of this kind (OPEN)
  float hundred_m_s = 12.9f;   // a man takes this long for 100 m
  float start_s = 0.5f;        // and the ball may come this much sooner
  float meet_m = 3.0f;         // 0x140A907C0's radius
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::reach_the_ball
