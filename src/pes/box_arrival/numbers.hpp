// The numbers of the question the second-line run asks about a place (0x140596010), each PES's own.
#pragma once

namespace pes::box_arrival {

struct Numbers {
  float short_of_box_m = 5.0f;      // a place further short than this is always fine
  float wide_share = 50.0f;         // percent of the way from the goal area's side to the box's: wider than that is fine inside it
  float heading_within_deg = 65.0f; // the asker's angle this near the side's heading is fine
  float carrier_turned_deg = 90.0f; // the man on the ball may face no further from it
  float ball_across_m = 35.0f;
  float going_short_of_box_m = 7.0f;  // one not making for the box beyond this is fine
  float asked_ahead_m = 5.5f;       // for 0x140A4E250
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::box_arrival
