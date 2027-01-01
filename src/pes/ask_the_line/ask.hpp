// A question about the straight way from one point to another, for a man: PES's 0x14063DE20, given the way as a start, a bearing and a length.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::ask_the_line {

template <typename He>
void AskTheWay(He& he, const Numbers& n = kPes) {
  he.LookAtTheSide();
  const float bearing = he.BearingOfTheWay();
  const auto from = he.From(), to = he.To();
  const float x = from.x - to.x, z = from.z - to.z;
  he.Ask(bearing, std::sqrt(z * z + x * x), n.one, n.other);
}

}  // namespace pes::ask_the_line
