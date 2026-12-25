// The sine as PES has it (0x140A92C80): straight lines between 512 steps a quarter turn, each step rounded to six decimals.
#pragma once
#include <array>
#include <cmath>
#include <numbers>

namespace pes {

inline constexpr int kSineSteps = 512;

inline const std::array<float, kSineSteps + 1>& SineSteps() {
  static const auto steps = [] {
    constexpr double kDecimals = 1e6;
    std::array<float, kSineSteps + 1> s;
    for (int i = 0; i <= kSineSteps; ++i) s[i] = float(std::round(std::sin(std::numbers::pi / 2 * i / kSineSteps) * kDecimals) / kDecimals);
    return s;
  }();
  return steps;
}

inline float Sine(float degrees) {
  constexpr float kFullTurn = 360.0f, kHalfTurn = 180.0f, kQuarterTurn = 90.0f;
  if (degrees <= 0) degrees += kFullTurn;
  else if (degrees >= kFullTurn) degrees -= kFullTurn;
  float sign = 1;
  if (degrees >= kHalfTurn) degrees -= kHalfTurn, sign = -1;
  if (degrees >= kQuarterTurn) degrees = kHalfTurn - degrees;
  const float at = degrees / kQuarterTurn * float(kSineSteps);
  const int step = int(at);
  if (step < 0 || step >= kSineSteps) return sign;
  const float beyond = at - float(step);
  const auto& steps = SineSteps();
  return ((1 - beyond) * steps[step] + beyond * steps[step + 1]) * sign;
}

}  // namespace pes
