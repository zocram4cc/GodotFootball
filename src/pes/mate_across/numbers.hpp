// The numbers of 0x1405AB180: is a mate with order 30 going to about the same place across the pitch?
#pragma once

namespace pes::mate_across {

struct Numbers {
  float least_asked = 50.0f;  // below this the question is not asked
  int order = 30;
  float most_ranked = 60.0f;  // the team's number for the mate at most this, and at most the one asked with
  float across_m = 10.0f;     // his target's z this near the spot's
};

}  // namespace pes::mate_across
