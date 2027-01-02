// Every number of putting a man's motion object at a place (PES's 0x1409232C0). Values are PES2021.exe's.
#pragma once
#include <cstdint>

namespace pes::set_man_down {

struct Numbers {
  // Where one who is not on the pitch is put: in a row, 5 m apart, off the touchline.
  float apart_m = 5, first_x = -30, row_z = 40;
  uint8_t held_state = 23;  // the match's byte in which his heading is set to nothing
};

inline constexpr Numbers kPes{};

}  // namespace pes::set_man_down
