// A list of small numbers: the first 128 in itself, the rest in a growing array behind it.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::small_list {

struct Spill {
  uint16_t *begin, *end, *room;
};
struct List {
  uint16_t own[128];
  int32_t count;  // of `own`
  uint32_t unknown_104;
  Spill spill;
};

// `grow` makes room for one more in the spill, `put` stores there. A value that already lies in the spill is copied from its new place.
template <typename Grow, typename Put>
void Append(List& list, const Numbers& n, const uint16_t& value, Grow grow, Put put) {
  if (list.count < n.inline_capacity) {
    list.own[list.count] = value;
    ++list.count;
    return;
  }
  Spill& spill = list.spill;
  const uint16_t* from = &value;
  const bool inside = !(from >= spill.end) && !(spill.begin > from);
  const int64_t index = inside ? from - spill.begin : 0;
  if (spill.end == spill.room) grow(spill);
  if (spill.end != nullptr) put(spill.end, inside ? spill.begin[index] : value);
  ++spill.end;
}

}  // namespace pes::small_list
