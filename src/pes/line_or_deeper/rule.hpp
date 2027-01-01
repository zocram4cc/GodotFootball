// How deep a side's back line really is (0x140625A70): the line, or its deepest man if he is already behind it.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::line_or_deeper {

// `end` is the sign of x at the side's own goal. `He` says where the line and the man are.
template <class He>
float Depth(He& he, const Numbers& n) {
  const uint32_t man = he.DeepestMan();
  const float line = he.Line();
  if (man > 21) return line;
  const float his = he.XAhead(man, n.ahead_s);
  const float end = float(he.End());
  return end * line > end * his ? his : line;
}

}  // namespace pes::line_or_deeper
