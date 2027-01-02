// The numbers of the heading a held-back man takes (0x1409F2820); PES's values.
#pragma once

namespace pes::held_heading {

struct Numbers {
  float keep_forward_within_deg = 20.0f;  // forward itself
  float take_listed_within_deg = 50.0f;   // else the way opposite the listed one
  float aside_deg = 90.0f;                // else this far to the side of forward
  float half_turn_deg = 180.0f, turn_deg = 360.0f;
};

}  // namespace pes::held_heading
