// PES 0x14063B300 (asked by 0x14063BAD0): the merge of a sort, of two runs of 24-byte records into `out`. The second run's record
// goes first only when `comes_first` says so; what is left of either run is copied by the caller of this.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::merge_records {

// Moves both runs on as it takes from them and answers where the output has got to. Either run must not be empty.
template <class Before, class Copy>
uint64_t Merge(uint64_t& first, uint64_t first_end, uint64_t& second, uint64_t second_end, uint64_t out, const Before& comes_first,
               const Copy& copy) {
  while (first != first_end && second != second_end) {
    uint64_t& from = comes_first(second, first) ? second : first;
    copy(out, from);
    out += Numbers::kBytes;
    from += Numbers::kBytes;
  }
  return out;
}

}  // namespace pes::merge_records
