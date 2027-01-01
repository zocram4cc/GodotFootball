// Every number of "may he go there" (PES's 0x1405A6DE0). Values are PES2021.exe's.
#pragma once

namespace pes::may_go_there {

struct Numbers {
  int past_percent = 100;                       // a number of this or more and the answer is no (OPEN what it counts)
  float within_m = 4, within_wide_m = 6.5f;     // the point is this near him
  float unknown_10 = 10;                        // handed to 0x1405976D0 and 0x1404C8DC0
  float speed_made_of_mph = 0.694444418f;        // metres a second, divided by the ticks of one: the speed asked of 0x140A6C6D0 and 0x140458740
  float off_his_run_deg = 20;                   // running, he may be no further off the point than this
  float opponent_cone_deg = 26, opponent_level_m = 3;
  float opponent_speed = 18.0555573f;           // handed to 0x14069CD40 (65 km/h)
};

inline constexpr Numbers kPes{};

}  // namespace pes::may_go_there
