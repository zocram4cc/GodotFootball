// The numbers of "is his way across open", to read and to tune. PES's own. Lengths are metres, angles degrees, times seconds.
#pragma once
#include <cstdint>

namespace pes::run_across {

struct Numbers {
  uint32_t first_action = 29, actions = 3;  // OPEN which of the team's actions
  int asks_kind = 1;                        // OPEN: the mate's answer of 0x140A580A0 under which it is looked at
  float ball_line = -2;                     // m, of 0x140A4C9A0
  float ahead_seconds = 0.2f;               // where he is judged from
  float along_our_way = 15;                 // degrees off the team's heading under which nothing is looked at
  float their_far_squared = 225;            // m^2: with their next man nearer than this the looking ends, open
  float ahead_of_me = -1;                   // m, of 0x140A4C720
  float covers = 75;                        // degrees between him and the place: closer than this he is in the way
};

inline constexpr Numbers kPes{};

}  // namespace pes::run_across
