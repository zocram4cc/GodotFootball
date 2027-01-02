// While his side has an entry of kind 3 that nobody has taken: does this man count for it? 1 by his place in the side, 2 because he
// stands short of a line of the field, 0 not at all. What the entry is: OPEN.
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::open_entry {

template <typename He>
int HowHeCountsForTheOpenEntry(He& he, const Numbers& n, int man, bool only_by_place) {
  const int side = man >= 11 && man < 22;
  bool open = false;
  for (int k = 0; k < n.entries && !open; ++k)
    open = he.EntryKind(side, k) == n.kind && he.EntryTaker(side, k) == n.nobody;
  if (!open) return 0;
  he.LookUpTheSide(side);
  const bool known = static_cast<uint32_t>(man) <= n.last_player;
  const int place = known ? man % 11 : 0;
  if (!known || !he.Playing(man)) return 0;
  if (place < 11) {
    const int value = he.SideValue();
    if (he.PlaceFlag(place) && (value == n.team_value_a || value == n.team_value_b)) return 1;
    const int role = he.Role(place);
    if (role == n.role_a || role == n.role_b) return 1;
  }
  if (only_by_place) return 0;
  const float at = std::fabs(he.HisValue(man));
  return he.FieldLine() > at ? 2 : 0;
}

}  // namespace pes::open_entry
