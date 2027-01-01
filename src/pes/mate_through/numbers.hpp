// The numbers of 0x142123750, in PES's own values.
#pragma once
#include <cstdint>

namespace pes::mate_through {

struct Numbers {
  float ahead_of_ball_deg = 90.0f;  // where he will be in a second, off the team's heading, from the place of the ball's object
  float least_of_477130 = 15.0f;    // OPEN what 0x140477130 gives
  float goalward_deg = 60.0f;       // his running, off the line to the goal
  float near_goal_m2 = 400.0f;      // from here in, no search for a man in the way is made

  // Further out: a man of the other side is searched ahead of him (0x14063D2F0).
  float cone_least_deg = 60.0f, cone_wide_deg = 60.0f;  // wider the further the ball is across from him
  float cone_across_from_m = 5.0f, cone_across_full_m = 30.0f, cone_across_ramp_m = 25.0f;
  float search_beyond_m = 5.0f;
  uint32_t search_unknown_bits = 0x404040FF;  // a float handed on as it is
  float lead_turn_deg = 5.0f;                 // handed to 0x140A92C80 as its second figure

  // With the team's switch on (the carrier's record, +0x3C).
  float nearby_m2 = 49.0f;
  int much_better_by = 5;       // of one rating of the two men
  int great_rating = 90;        // either of two ratings above this
  int great_pair = 170;         // or two others together above this
  float alone_m2 = 64.0f;

  // What 0x14063DE20 is given.
  float reach = 6.0f, length = 10.0f, width = 2.0f;
  uint32_t last = 65535;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::mate_through
