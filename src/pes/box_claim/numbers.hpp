// The numbers of the goalkeeper's look along a ball's flight for a place to take it in his own area. Values are PES's own.
#pragma once

namespace pes::box_claim {

struct Numbers {
  int ticks_most = 250;            // no tick of the flight beyond this
  float inside_area_m = 3;         // the ball this far inside the area's front line and side lines
  float high_when_unlimited_m = 100, low_when_unlimited_m = -100;
  float reach_full = 180;          // what the keeper's value from 0x14124DAD0 is divided by (INF: his reach)
  int dive_kind = 0x3C, take_kind = 0x3A;  // handed to 0x1405912D0: may an opponent get there (OPEN which is which)
  int early_parts_of_8 = 5;        // of a second: 0.625 s
  int since_first_parts = 10;      // a second divided by this: 0.1 s
  int event_exempt = 6;
};

}  // namespace pes::box_claim
