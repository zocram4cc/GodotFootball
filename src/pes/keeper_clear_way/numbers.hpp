// The numbers of the clearing rules; PES's values.
#pragma once

namespace pes::keeper_clear_way {

struct Numbers {
  int ways = 32;          // directions looked at
  float apart_deg = 11.25f;  // between two of them
  float half_turn_deg = 180.0f, turn_deg = 360.0f;
};

}  // namespace pes::keeper_clear_way
