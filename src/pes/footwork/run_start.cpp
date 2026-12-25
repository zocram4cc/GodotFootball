#include "run_start.hpp"

#include <cmath>

namespace pes::footwork {
namespace {

bool IsWithin(float x, const Range& range) { return x > range.from && x < range.to; }

}  // namespace

Stride StrideOf(int foot) { return {.mirrored = foot == 1 || foot == 2, .on_the_way = foot == 1 || foot == 3}; }

float PhaseOf(const Stride& stride) {
  constexpr float kBeginning = 0, kThreeQuarters = 0.75f;
  return stride.on_the_way ? kThreeQuarters : kBeginning;
}

bool IsReadyToRun(const Posture& posture, const StartNumbers& numbers) {
  return std::abs(posture.body_turn) < numbers.ready_turn && posture.head_height > posture.height - posture.body * numbers.ready_crouch &&
         IsWithin(posture.left_foot, numbers.ready_left) && IsWithin(posture.right_foot, numbers.ready_right);
}

}  // namespace pes::footwork
