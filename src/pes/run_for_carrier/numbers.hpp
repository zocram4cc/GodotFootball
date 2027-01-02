// The numbers of whether a run may be made on what the man with the ball is about. Values are PES's own, as the program holds them.
#pragma once

#include <cstdint>

namespace pes::run_for_carrier {

struct Numbers {
  int most_made = 1;                   // the sixth argument (INF: runs of the kind already made)
  float called_across_m = 7;           // from the place his side has named
  float first_squared_most = 196;      // 14 m, squared (OPEN of what)
  float second_squared_most = 484;     // 22 m, squared (OPEN of what)
  float off_the_attack_least_deg = 75;  // of the first bearing
  float off_the_attack_most_deg = 20;   // of the second
  float sector_deg = 30, sector_more_m = 10;
  float carrier_turned_most_deg = 75;
};

}  // namespace pes::run_for_carrier
