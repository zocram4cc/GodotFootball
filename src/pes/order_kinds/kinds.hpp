// Two questions about orders: has a man of the team the other of the pair 39 and 30 (0x1405A2540), and is this order a run (0x1405A4790).
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::order_kinds {

// team_orders: the 11 orders. True where one is 39 (asked with 39), or 30 (asked with anything else).
bool AManHasTheOrder(const int32_t* team_orders, int asked, const Numbers& numbers);

// flag decides for order 39, pick (6 or 7) for order 47.
bool IsARun(int order, bool flag, uint8_t pick);

}  // namespace pes::order_kinds
