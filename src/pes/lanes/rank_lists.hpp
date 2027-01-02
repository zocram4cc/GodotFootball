// Two lists of men, one of each side, each man with a value: put in order, and each man's place in his list noted.
// The order itself is PES's (a comparison of its own over the values); empty places are dropped and left at the end.
#pragma once
#include <cstddef>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

struct Ranked {
  int32_t man;  // 255: none
  float value;
};

struct Ranks {             // as PES lays it out
  Ranked list[2][11];
  uint8_t count[2];
  uint8_t place_of[22];    // of each man in his side's list
};

// W answers from PES: quick_sort(side, count), gather(ranked, at) (keeps a man aside), sort_aside(side, count) (orders those aside),
// aside(at).
template <typename W>
void RankLists(W& w, Ranks& ranks, bool by_quick_sort, const Numbers& n = kNumbers) {
  for (int side = 0; side < 2; ++side) {
    if (ranks.count[side] == 0) continue;
    if (by_quick_sort) {
      w.quick_sort(side, ranks.count[side]);
      continue;
    }
    uint32_t kept = 0;
    for (Ranked& one : ranks.list[side]) {
      if (uint32_t(one.man) <= n.last_man) w.gather(one, kept++);
      one = {int32_t(n.nobody), 0.0f};
    }
    w.sort_aside(side, kept);
    for (uint32_t i = 0; i < kept; ++i) ranks.list[side][i] = w.aside(i);
  }
  for (uint8_t& place : ranks.place_of) place = uint8_t(n.no_place);
  uint8_t* const record = reinterpret_cast<uint8_t*>(&ranks);
  for (int side = 0; side < 2; ++side)
    // A man of no one (255) among the counted would be noted past the record, as in PES.
    for (int i = 0; i < ranks.count[side]; ++i)
      record[offsetof(Ranks, place_of) + int64_t(reinterpret_cast<const Ranked*>(record)[side * 11 + i].man)] = uint8_t(i);
}

}  // namespace pes::lanes
