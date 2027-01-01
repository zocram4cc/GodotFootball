// The five makers (0x1406B3DB0 and its like): which of PES's order makers each takes; PES's numbers, names OPEN.
#pragma once
#include <cstdint>

namespace pes::order_makers {

struct Numbers {
  uint32_t at_3db0 = 49, at_3e40 = 34, at_3ee0 = 30, at_3f70 = 62, at_43e0 = 53;
};

}  // namespace pes::order_makers
