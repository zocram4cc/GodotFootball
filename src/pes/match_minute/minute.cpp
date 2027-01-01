#include "minute.hpp"

#include <algorithm>

namespace pes::match_minute {

uint32_t Minute(int32_t period, uint32_t played, const Numbers& n) {
  switch (uint32_t(period)) {
    case 0: return 0;
    case 1: return std::min(played, n.half);
    case 2: return n.half;
    case 3: return std::min(played + n.half, n.full);
    case 4: return n.full;
    case 5: return std::min(played + n.full, n.first_extra);
    case 6: return n.first_extra;
    case 7: return std::min(played + n.first_extra, n.second_extra);
    default: return played;
  }
}

}  // namespace pes::match_minute
