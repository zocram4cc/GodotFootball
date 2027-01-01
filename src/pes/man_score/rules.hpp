// A man's score, 0 to 255, while play does not go on (0x140923FB0). What asks for it uses it for: OPEN. No address of PES's here. Metres, degrees.
#pragma once
#include <cmath>
#include <cstdint>

namespace pes::man_score {

struct Numbers {
  float facing_full = 90;                        // this far off his side's angle the facing part is zero, farther it is negative
  float across_full = 34, across_weight = 10;    // in restarts of kind 5 the distance from the middle line of the pitch counts instead
  float ball_weight_in_kind_3 = 3;
  float scale = 25;
  int32_t kind_across = 5, kind_ball = 3;        // of the restart (OPEN)
};

inline constexpr Numbers kPes{};

// 1 right there, 0 from half the pitch's length on.
inline float Nearness(float distance, float half_length) {
  const float part = 1.0f - distance / half_length;
  return 0.0f > part ? 0.0f : part;
}

inline float FacingPart(float his, float his_sides, const Numbers& n = kPes) { return 1.0f - std::fabs(his - his_sides) / n.facing_full; }

inline float AcrossPart(float z, const Numbers& n = kPes) { return std::fabs(z) / n.across_full * n.across_weight; }

// The place along the pitch counts twice.
inline uint8_t Score(float near_the_place, float near_the_ball, float third, int32_t kind, const Numbers& n = kPes) {
  if (kind == n.kind_ball) near_the_ball *= n.ball_weight_in_kind_3;
  return static_cast<uint8_t>(static_cast<int64_t>((near_the_ball + near_the_place * 2.0f + third) * n.scale));
}

}  // namespace pes::man_score
