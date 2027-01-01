// Does the man with the ball, or the one of his side about to get it, have this man in mind (0x140A54130)?
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::in_the_carriers_mind {

template <class He>
bool Is(He& he, const Numbers& n, int plan) {
  const uint32_t carrier = he.Carrier();  // 255: none
  if (carrier > 21) return false;
  if (he.WhomHeHasInMind(carrier) != he.Me()) return false;
  return plan == n.any_plan || he.WhatHeHasInMind(carrier) == plan;
}

}  // namespace pes::in_the_carriers_mind
