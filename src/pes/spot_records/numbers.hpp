// Places in the small records of PES's 0x14063C4B0 to 0x14063C930.
#pragma once
#include <cstdint>

namespace pes::spot_records {

inline constexpr uint64_t kViewClearedFrom = 0x10, kViewClearedOne = 0x18, kViewPartOne = 0x38, kViewPartOther = 0x44;
inline constexpr uint64_t kNoSpot = 0x143449F38;  // PES's own empty spot, what a list gives past its end

}  // namespace pes::spot_records
