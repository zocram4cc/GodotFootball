// 0x14092AD40: a record's time as six shares of a match, each a byte. Asked by 0x140925470. What the record is, and the six, is OPEN.
#pragma once
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::time_share {

inline constexpr uint64_t kShares = 0x1A468, kTime = 0x1A480;  // six bytes; the time they are of, a float
inline constexpr int kCount = 6;

// `which` is one of the six, or 6 for all of them.
void Write(PesState& s, uint64_t record, int32_t which);

}  // namespace pes::time_share
