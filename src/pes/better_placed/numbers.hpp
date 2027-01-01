// The numbers of 0x14052DD90: is one man better placed than another. Lengths in metres, angles in degrees. Read from PES's program.
#pragma once
#include <cstdint>

namespace pes::better_placed {

struct Numbers {
  int32_t registry_object = 188;      // of the manager's registry: it holds the angle margin (+0xE0, OPEN what file)
  int32_t rule_asked = 13;            // 0x140A63950 (OPEN)
  int32_t caution_from = 3;           // the team's count (+0xB8A4, OPEN) from which the keep-out below holds
  int32_t match_phase_keeping = 5;    // match+0x1554 in which the count is not looked at (OPEN)
  float held_back_m = 3.0f;           // more asked when the first man is the one noted for the present man
  float held_angle_deg = 10.0f;       // the same, on the angle
  float behind_allowed_m = 5.0f;      // he may be this far behind the present man along the pitch
  float width_share = 0.7f;           // of his being further out, against being behind
  float wide_margin_m = 5.0f;         // inside the wide line
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::better_placed
