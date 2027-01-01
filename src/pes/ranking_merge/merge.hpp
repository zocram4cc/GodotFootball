// Two rankings, each ascending by its value, made into one (0x140A78640: the merge step of PES's sort of {man, value} pairs).
#pragma once
#include <cstdint>

namespace pes::ranking_merge {

struct Entry {
  uint32_t man;
  float value;
};

// Writes into `out`, ties from the first. With `second_in_place` what is left of the second is not copied and the answer is where it would go;
// else the answer is the end of all.
Entry* Merge(const Entry* first, const Entry* first_end, const Entry* second, const Entry* second_end, Entry* out, bool second_in_place);

}  // namespace pes::ranking_merge
