// May this man take part in what his side is doing? Rules only; pes_adapter.cpp answers from PES's match.
#pragma once
#include <cstdint>

namespace pes::take_part {

// A man on one of the moves 4, 5 or 89 may not (OPEN what they are). Any other is judged by PES from his side's word for him and from his state.
template <typename Him>
bool MayTakePart(Him& he, bool first, bool second) {
  const int32_t move = he.Move();
  if (move == 4 || move == 5 || move == 89) return false;
  return he.JudgedByHisSidesWord(first, second);
}

}  // namespace pes::take_part
