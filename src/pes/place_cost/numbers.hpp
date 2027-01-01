// The numbers of a place's cost to a man (0x14061A160), read from PES's program. The cost is in metres; angles in degrees.
#pragma once

namespace pes::place_cost {

struct Numbers {
  float penalty_m = 10.0f;             // added for each of the three
  float near_m2 = 2.0f;                // so near, his turn is not looked at
  float off_team_way_max_deg = 85.0f;  // the way there off the way the team faces
  float off_direction_max_deg = 93.0f;  // off the reverse of the analysis' direction of him (0x140A71260, OPEN of what)
  float away_from_ball_turn_deg = 45.0f;  // off the team's way, when further out and away from the ball's side
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::place_cost
