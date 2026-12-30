// The numbers of the sort of a team's men into lines. No tuning is involved: PES loads nothing for it.
#pragma once
#include <cstdint>

namespace pes::men_by_lines {

inline constexpr uint64_t kOrderOfMen = 0x1405F6380;  // PES's comparison, handed to its sort
// Each man's entry is built at [rsp + 0x40] of 0x1405F9CD0: bytes 2 and 3 of it are never written there, and go into the list as they lie.
inline constexpr uint64_t kUnwrittenOfAMan = 0x0A;  // bytes above the stack pointer at the call

}  // namespace pes::men_by_lines
