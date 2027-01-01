// Filling the record of a man's next action: its numbers from PES's tables, where it heads, which action it is, and the exceptions that
// turn one action into another. Which action is chosen stays PES's (0x1409F2450); the words of the record are OPEN but for their use.
#pragma once
#include <cstdint>

namespace pes::lanes {

// Bit k set: state k of a man.
inline constexpr uint64_t kStatesThatAsk = 4618441417868443680ull;
// Bit k set: action k gets the word at +0x54.
inline constexpr uint64_t kActionsWithWord = 36028797018964008ull;

inline bool In(uint64_t set, uint32_t k, uint32_t last) { return k <= last && ((set >> k) & 1); }

}  // namespace pes::lanes
