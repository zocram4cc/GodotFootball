// Whether the noted target and a place lie on opposite sides of a man, across the pitch. No address of PES's here.
#pragma once

namespace pes::either_side_of_him {

inline bool Are(float his_across, float target_across, float place_across) {
  return (0 > target_across - his_across) != (0 > place_across - his_across);
}

}  // namespace pes::either_side_of_him
