// 0x140A59CA0: his rank by his place in his side's ordering, the two named men first.
#pragma once
#include <cstdint>

namespace pes::among_first {

inline constexpr int kSideSize = 11, kNowhere = 25;
inline constexpr uint32_t kPlayers = 22;

// `Says`: Listed(i) -> the i-th of his side's ordering or 255, TableRank(k), Restarting(), Named(n) (two), Variant() (asker +0x14),
// Held(man) -> the last exception applies.
template <class Says>
bool IsAmongTheFirst(Says& says, uint32_t man, int limit) {
  int at = kNowhere;
  for (int i = 0; i < kSideSize; ++i)
    if (says.Listed(i) == man) {
      at = i;
      break;
    }
  const uint32_t key = uint32_t(man < uint32_t(kSideSize) ? at : at + kSideSize);
  if (key >= kPlayers) return false;
  int rank = says.TableRank(key);
  if (says.Restarting()) {
    for (int n = 0; n < 2; ++n)
      if (says.Named(n) == man) rank = 0;
    const bool of_the_side = says.Variant() != 0 ? man <= 10 : man - 11 <= 10;
    if (of_the_side && says.Held(man)) return true;
  }
  return rank <= limit;
}

}  // namespace pes::among_first
