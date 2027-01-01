#include "kinds.hpp"

namespace pes::order_kinds {

bool AManHasTheOrder(const int32_t* team_orders, int asked, const Numbers& numbers) {
  const bool want_first = asked == numbers.pair_first;
  for (int number = 0; number < 11; ++number) {
    const int order = team_orders[number];
    if (order != numbers.pair_first && order != numbers.pair_second) continue;
    if ((order == numbers.pair_first) == want_first) return true;
  }
  return false;
}

bool IsARun(int order, bool flag, uint8_t pick) {
  switch (order) {
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 36:
    case 37:
    case 44:
      return true;
    case 39:
      return flag;
    case 47:
      return pick == 6 || pick == 7;
    default:
      return false;
  }
}

}  // namespace pes::order_kinds
