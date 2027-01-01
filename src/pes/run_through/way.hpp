// 0x1405AABA0: a man with one of theirs on him: is there a way from where he is going, through `point`, and on? Asked by 0x14059BA60.
#pragma once
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::run_through {

bool Open(PesState& s, uint64_t asker, int32_t man, uint64_t point);

}  // namespace pes::run_through
