// Is he a man to look for with a high ball (0x140644F10)? Tall, or a good header, or with one of two skills.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::good_in_the_air {

template <class He>
bool Is(He& he, const Numbers& n) {
  if (he.Listed(n.height) >= n.tall_cm) return true;
  if (he.Listed(n.heading) > n.heads_above) return true;
  he.LookAtHisSide();
  return he.Has(n.cards[0]) || he.Has(n.cards[1]);
}

}  // namespace pes::good_in_the_air
