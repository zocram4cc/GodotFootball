// A man worth centring to: tall and good in the air. Counts in the choice of the cross's man (centering_get_choose).
#pragma once

namespace pes::support_place {

// `ability(k)` is PES's ability k of him. That 49 is his height in cm and 20 and 29 are his heading and jumping is INF from the limits.
template <typename Ability>
bool IsTallAndGoodInTheAir(Ability ability) {
  constexpr int kHeightCm = 49, kHeading = 20, kJumping = 29;
  constexpr int kTallCm = 188, kGood = 78;
  if (ability(kHeightCm) < kTallCm) return false;
  return ability(kHeading) >= kGood || ability(kJumping) >= kGood;
}

}  // namespace pes::support_place
