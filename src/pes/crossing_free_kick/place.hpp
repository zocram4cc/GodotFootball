// Is this a free kick to be defended like a cross (PES 0x140510B50; INF name)? It has to be in the taker's attacking half, and either
// out wide (beyond field +0x1C), or deep (beyond +0x18), or else what 0x140510C40 says no to.
#pragma once

#include "numbers.hpp"

namespace pes::crossing_free_kick {

template <class Kick>
bool IsOne(Kick& kick) {
  if (kick.IsMatchAtOne() || !kick.IsAFreeKick()) return false;
  kick.LookUpTheTakers();
  const float up = kick.UpTheField();
  if (0.f > up) return false;
  if (!kick.IsInsideTheWidth()) return true;
  if (kick.IsDeep(up)) return true;
  return !kick.IsTheOtherKind();
}

}  // namespace pes::crossing_free_kick
