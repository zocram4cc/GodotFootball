// The list of ten and its emptying.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::empty_ten {

struct List {
  int32_t count;
  struct {
    int32_t player, second;
  } place[kPlaces];
};
static_assert(sizeof(List) == 0x54);

inline void Empty(List& list) {
  list.count = 0;
  for (auto& place : list.place) place = {kNobody, kSecond};
}

}  // namespace pes::empty_ten
