// The numbers of 0x14210ECA0: the record made for what a man was asked. Read from PES's program.
#pragma once
#include <cstdint>

namespace pes::idle_or_asked {

struct Numbers {
  int32_t idle_action = 26;        // one more outside match state 3 (+0x116C)
  int32_t idle_match_state = 3;
  uint64_t idle_unknown_30 = 2;    // OPEN
  uint64_t idle_unknown_40 = 151;  // OPEN
  int32_t asked_alone = 12;        // this asked: kind 1
  int32_t asked_first = 14, asked_count = 3;  // these: kind 5; any other: kind 4
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::idle_or_asked
