// The numbers of the place led away from a point (0x140596560), read from PES's program. Angles in degrees.
#pragma once

namespace pes::lead_place {

struct Numbers {
  float along_team_way_deg = 18.0f;  // a way further than this from the team's own is turned
  float turned_share = 0.4f;         // of the difference, with the ball on the other side of him from the point
  float lead_m = 7.0f;               // how far the point is moved on
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::lead_place
