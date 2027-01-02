// The numbers of "is their man on the way of the ball" (0x142120BD0); PES's values.
#pragma once

namespace pes::way_watched {

struct Numbers {
  float facing_within_deg = 60.0f;  // of me to the noted place, against the way asked about; also the cone round their man
  int record_count_at_most = 1;     // OPEN: what +0xB48 counts
  float least_length_m = 10.0f;
  float listed_at_least = 64.0f, man_at_least = 64.0f, figure_near = 81.0f;
  float near_share = 0.5f, reach_of = 3.0f;  // of the way's length
};

}  // namespace pes::way_watched
