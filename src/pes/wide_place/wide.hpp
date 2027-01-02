// Whether a man may take a wide place in his own half (PES's conditions). No address of PES's here.
#pragma once
#include <cmath>

namespace pes::wide_place {

struct Numbers {
  float more_for_the_listed_m = 1.2000000476837158f;  // the man the list names for this slot must be so much wider
};
inline constexpr Numbers kPes;

template <class Man>
bool IsFor(Man& he, const Numbers& n = kPes) {
  if (he.Sign() * he.PlaceUp() > 0) return false;
  const float extra = he.IsTheSlotsListedMan() ? n.more_for_the_listed_m : 0;
  if (extra + he.BoxHalfWidth() > std::fabs(he.PlaceAcross())) return false;
  return !he.TeamHoldsSomethingForHim() && !he.PassesPesTest();  // OPEN both
}

}  // namespace pes::wide_place
