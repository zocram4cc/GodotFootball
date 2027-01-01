// The numbers of 0x1405A8DF0: may a run under way be given up. Read from PES's program.
#pragma once
#include <cstdint>

namespace pes::run_given_up {

struct Numbers {
  int32_t first_running_state = 0x1E;  // this state and the next: runs into space (INF for the second)
  float run_age_s = 3.0f;              // the run is at least this old
  float gap_short_of_m = -7.0f;        // 0x140A4C9A0 with this must say yes, and with the next no (OPEN what it asks)
  float gap_past_m = 1.0f;
  float man_near_m2 = 14.44f;          // 3.8 m: the man of 0x140A62850 is no further off (INF: his marker)
  float deep_margin_m = 4.0f;          // from the goal line: nearer it, more is asked
  float heading_speed = 0.6944444f;    // 2.5 km/h in m/s
  float slow_kmh = 10.0f;              // slower than this he may give up
  float holder_turned_away_deg = 75.0f;  // or with the holder's heading this far off him
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::run_given_up
