// The numbers of "does their man on the ball get there first" (0x1405A1310); PES's values.
#pragma once

namespace pes::holder_race {

struct Numbers {
  float near_holder_m2 = 36.0f;      // one of the men on the pitch is asked about only this near him
  float look_along_m = 100.0f, his_way_m = 25.0f;
  float kmh_share = 0.6944444f;      // over the ticks of a second, handed to PES's speed and heading questions
  float hundred_m = 100.0f;          // the speeds below are seconds to run this far
  float walking_s = 32.7f, running_s = 12.9f, his_s = 22.5f;
  float full_run_share = 0.8f;
  float margin_m = 3.5f, margin_fast_m = 7.0f;
  float turned_over_deg = 60.0f;
  float reach_m = 5.0f, reach_turned_m = 15.0f;  // round the crossing, plus the margin
  int running_body = 4;              // 0x140A58320: this kind runs as fast as the holder; OPEN
  float delay_s = 0.2f, delay_turned_s = 0.5f, round = 0.5f;
};

}  // namespace pes::holder_race
