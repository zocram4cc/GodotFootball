// May this man make the run from the second line (PES 0x140A534A0; asked by 0x14060EBF0)? His role says so, or, for roles 0 and 1,
// one of two flags the side keeps for him.
#pragma once

#include "numbers.hpp"

namespace pes::second_line_allowed {

template <class Man>
bool IsAllowed(const Man& he) {
  if (he.Role() == kNumbers.role_always) return true;
  if (he.Role() > kNumbers.role_flagged_up_to) return false;
  return he.FirstFlag() || he.SecondFlag();
}

}  // namespace pes::second_line_allowed
