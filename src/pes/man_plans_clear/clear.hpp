// Empties the table of 0x142118E00 (asked by 0x142119330): a head, a word a man, and two records a man with a list of both sides in each.
#pragma once
#include <cstddef>
#include <cstdint>

#include "numbers.hpp"

namespace pes::man_plans_clear {

inline constexpr int kTeamSize = 11, kSides = 2, kPlayers = 22;

struct Record {
  uint32_t zero, kind;
  uint64_t kind_wide, zero_10;
  uint64_t entry[kPlayers];           // a list as 0x140A79640 sorts it
  uint8_t count[kSides], rank[kPlayers];
  uint64_t zero_e0[3];
};
static_assert(sizeof(Record) == 0xF8 && offsetof(Record, entry) == 0x18 && offsetof(Record, count) == 0xC8 && offsetof(Record, zero_e0) == 0xE0);

struct Table {
  uint64_t zero_head[7];
  uint32_t zero_38;
  uint32_t word[kTeamSize];           // from +0x3C
  Record first[kTeamSize], second[kTeamSize];
};
static_assert(offsetof(Table, word) == 0x3C && offsetof(Table, first) == 0x68 && offsetof(Table, second) == 0xB10);

void Clear(Table& t, const Numbers& n);

}  // namespace pes::man_plans_clear
