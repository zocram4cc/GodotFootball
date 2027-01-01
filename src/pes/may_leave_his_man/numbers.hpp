#pragma once

namespace pes::may_leave_his_man {

struct Numbers {
  float at_the_carrier_m = 3.f;  // m: this near the man on the ball he may always go
  float mark_ahead_deg = 50.f;   // his mark this near the goal's line from the carrier: still may
  float apart_deg = 55.f;        // otherwise he and his mark have to lie this far apart, seen from the carrier
};

}  // namespace pes::may_leave_his_man
