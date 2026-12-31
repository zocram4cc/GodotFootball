// The thought of clearing the ball (PES's rules). No address of PES's here.
#pragma once

namespace pes::carrier_clear {

// In danger: away with it, the way PES finds for him.
template <class Man>
void ThinkOfClearing(Man& he) {
  if (he.IsInDanger()) he.Clear();
}

}  // namespace pes::carrier_clear
