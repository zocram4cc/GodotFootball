#include "merge.hpp"

#include <cstring>

namespace pes::ranking_merge {

Entry* Merge(const Entry* first, const Entry* first_end, const Entry* second, const Entry* second_end, Entry* out, bool second_in_place) {
  if (first != first_end && second != second_end) {
    do {
      // Not `second < first`: a value that is no number takes the first, as PES's comparison does.
      const bool second_first = first->value > second->value;
      *out++ = second_first ? *second++ : *first++;
    } while (first != first_end && second != second_end);
  }
  const size_t rest = size_t(first_end - first);
  std::memmove(out, first, rest * sizeof(Entry));
  out += rest;
  if (second_in_place) return out;
  const size_t others = size_t(second_end - second);
  std::memmove(out, second, others * sizeof(Entry));
  return out + others;
}

}  // namespace pes::ranking_merge
