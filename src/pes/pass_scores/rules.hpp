// A man's record and the weighted mean.
#pragma once
#include <cstdint>

namespace pes::pass_scores {

struct Score {
  float total, first, first_weight, second, second_weight, third, third_weight;
};
static_assert(sizeof(Score) == 0x1C);

inline void Mean(Score& s) {
  s.total = s.first * s.first_weight + 0.0f;
  s.total = s.second * s.second_weight + s.total;
  const float sum = s.third * s.third_weight + s.total;
  s.total = sum;
  const float weights = s.first_weight + 0.0f + s.second_weight + s.third_weight;
  if (weights != 0.0f) s.total = sum / weights;  // a NaN divides too, as PES
}

}  // namespace pes::pass_scores
