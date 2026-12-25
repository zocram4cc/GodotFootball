// A player's own dice. Every man on the pitch has one: all that is left to chance in what he does with his body and the ball is drawn from it, in the
// order he does it. The same seed gives the same match.
#pragma once
#include <cstdint>

namespace pes {

class Dice {
 public:
  explicit Dice(uint32_t& seed) : seed_(&seed) {}

  // 0 to sides - 1. No sides count as one.
  int Roll(int sides) { return Draw() % (sides ? sides : 1); }
  // The same, up or down from 0.
  int RollEitherWay(int sides) { return Chance(50) ? Roll(sides) : -Roll(sides); }
  bool Chance(int percent) { return Roll(100) < percent; }

  // Evenly from 0 to 1.
  float Share() {
    constexpr int kSteps = 27277;
    return float(Roll(kSteps)) / float(kSteps);
  }
  // The mean of so many shares: the more, the nearer to a half.
  float MeanShare(int draws) {
    float sum = 0;
    for (int n = 0; n < draws; ++n) sum += Share();
    return sum / float(draws);
  }

 private:
  // 0 to 32767.
  int Draw() {
    constexpr uint32_t kTimes = 0xD2DD4D1D, kPlus = 0x4513, kSeedBits = 0x7FFFFFFF;
    constexpr float kSeeds = 2147483648.0f, kDraws = 32768;
    *seed_ = (*seed_ * kTimes + kPlus) & kSeedBits;
    const int drawn = int(float(*seed_) / kSeeds * kDraws);
    return drawn < int(kDraws) ? drawn : int(kDraws) - 1;  // the highest seeds round up to kSeeds
  }

  uint32_t* seed_;
};

}  // namespace pes
