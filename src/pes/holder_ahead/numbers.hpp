// The numbers of "is their man on the ball coming at us between the box sides" (0x140611AE0); PES's values.
#pragma once
#include <cstdint>

namespace pes::holder_ahead {

struct Numbers {
  uint32_t state_of_their_team = 3;  // OPEN: what a team's +0xA50C counts
  float facing_within_deg = 70.0f;   // his facing and our side's heading
};

}  // namespace pes::holder_ahead
