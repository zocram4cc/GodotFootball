// PES's dice of one player: his own row of random numbers, from which every chance of his kicks is drawn.
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "pes_math.hpp"

namespace pes {

struct Dice {  // PES's math::Random; a player's lies at +0x32D0 of his match::AnimePlayer
  uint8_t unknown_00[0x10];
  uint32_t state;  // of the third of its rows, the one all of this uses

  // 0x140A92470: 0 to 32,767
  int Draw() {
    constexpr int kSides = 1 << 15;
    constexpr float kOfOne = 4.656612873077393e-10f;  // 1 / 2^31
    const int drawn = int(float(Next()) * kOfOne * float(kSides));
    return drawn < kSides ? drawn : kSides - 1;
  }
  // 0x1406E6BF0: 0 to `sides` - 1
  int Roll(int sides) { return Draw() % (sides ? sides : 1); }
  // 0x1406EBF30
  bool Chance(int percent) { return Draw() % 100 < percent; }
  // Evenly from 0 to 1.
  float Share() {
    constexpr int kSides = 27277;
    return float(Roll(kSides)) / float(kSides);
  }
  // 0x140861060: the mean of so many shares; the more, the nearer to a half.
  float MeanShare(int draws) {
    float sum = 0;
    for (int n = 0; n < draws; ++n) sum += Share();
    return sum / float(draws);
  }
  // 0x1406EAA10: as likely below 0 as above
  int RollEitherSide(int sides) {
    const bool above = Chance(50);
    const int roll = Roll(sides);
    return above ? roll : -roll;
  }
  // 0x140A92590: 0 to 99 around 50, mostly near it for a small `spread`: a bell curve (Box and Muller's), drawn again until it is in range
  int RollBell(float spread) {
    constexpr uint64_t kLogarithms = 0x1426548C0;  // of 1/512 to 1, times 4,096
    constexpr int kLogarithmSteps = 512, kSides = 1000, kAnswers = 100;
    constexpr float kLogarithmUnit = 0.000244140625f, kSpreadUnit = 3.5322299f, kMiddle = kAnswers / 2;
    const auto& logarithms = At<const float[kLogarithmSteps + 1]>(kLogarithms);
    for (;;) {
      const float place = float(Next() % kSides + 1) / float(kSides) * float(kLogarithmSteps);
      const float turn = float(Next() % kSides + 1) / float(kSides) * kFullTurn;
      const int step = int(place);
      const float logarithm = step == kLogarithmSteps ? 0 : (logarithms[step + 1] - logarithms[step]) * (place - float(step)) + logarithms[step];
      const float radius = std::sqrt(logarithm * kLogarithmUnit * -2.0f) * spread / kSpreadUnit;
      for (const float side : {Cosine(turn), Sine(turn)}) {
        const float answer = (1 + side * radius) * kMiddle;
        if (const int rounded = int((answer >= 0 ? 0.5f : -0.5f) + answer); unsigned(rounded) < unsigned(kAnswers)) return rounded;
      }
    }
  }

 private:
  uint32_t Next() { return state = (0x4513 - state * 0x2D22B2E3) & 0x7FFFFFFF; }
};
static_assert(offsetof(Dice, state) == 0x10);

}  // namespace pes
