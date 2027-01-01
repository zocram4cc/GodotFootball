// Who an early cross is for (0x142125BB0's rule). No address of PES's here.
#pragma once
#include <cstdint>

namespace pes::cross_mate {

inline constexpr uint32_t kNobody = 255;
inline constexpr int kAbility = 49;  // OPEN which: the highest of it wins, the first of equals

// Of the eleven of his side but himself, those who fit; `fits(man)` and `ability(man)` ask the match, in PES's order.
template <typename Fits, typename Ability>
uint32_t BestOfThoseWhoFit(int carrier, Fits&& fits, Ability&& ability) {
  const int side = carrier >= 11 && carrier < 22 ? 1 : 0;
  uint32_t best = kNobody;
  for (int k = 0; k < 11; ++k) {
    const uint32_t man = uint32_t(side * 11 + k);
    if (man > 21 || man == uint32_t(carrier) || !fits(man)) continue;
    if (best > 21) {
      best = man;
      continue;
    }
    const uint8_t held = ability(best);
    if (held < ability(man)) best = man;
  }
  return best;
}

}  // namespace pes::cross_mate
