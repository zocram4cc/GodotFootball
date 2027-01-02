#include "clear.hpp"

namespace pes::man_plans_clear {
namespace {

void Empty(Record& r, const Numbers& n) {
  r.zero = 0, r.kind = n.kind, r.kind_wide = n.kind_wide, r.zero_10 = 0;
  for (int side = 0; side < kSides; ++side) {
    r.count[side] = 0;
    for (int k = 0; k < kTeamSize; ++k) r.entry[side * kTeamSize + k] = n.nobody;
  }
  for (uint8_t& rank : r.rank) rank = n.unranked;
  for (uint64_t& z : r.zero_e0) z = 0;
}

}  // namespace

void Clear(Table& t, const Numbers& n) {
  for (uint64_t& z : t.zero_head) z = 0;
  t.zero_38 = 0;
  for (int i = 0; i < kTeamSize; ++i) {
    t.word[i] = 0;
    Empty(t.first[i], n);
    Empty(t.second[i], n);
  }
}

}  // namespace pes::man_plans_clear
