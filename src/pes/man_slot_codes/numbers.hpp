// The layout and codes of 0x1408C51F0.
#pragma once

namespace pes::man_slot_codes {

struct Numbers {
  int sides = 3;        // side numbers 0 to 2; 3 asks for the record's own
  int own_side = 3;
  int men = 11;         // a side
  int slots = 3;        // a man
  unsigned last_value = 12;  // a slot holds 0 to 12; anything asked out of range counts as 12
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::man_slot_codes
