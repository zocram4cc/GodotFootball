// The numbers of "has he reached the next point of his way" (0x140A76920); PES's values.
#pragma once

namespace pes::path_step {

struct Numbers {
  // How near counts as reached: grows with the pace when a further point follows.
  float slow_kmh = 8.0f, full_kmh = 18.5f, reach_grows_by = 1.0f, reach_least_m = 0.4f;
  float touch_full_kmh = 12.5f, touch_grows_by = 0.2f, touch_least_m = 0.3f;  // with a clip of 0x140A6E540
  // The last point.
  float arrived_m = 0.1f;
  float facing_deg = 60.0f, facing_arrived_deg = 135.0f;
  int walking_action = 5, action_63 = 63, action_17 = 17;  // OPEN: names
  unsigned step_608_first = 4, step_608_count = 3;         // OPEN: motion +0x608
  float ends_within_m2 = 0.0225f, ends_within_touch_m2 = 0.25f;
  // A point passed by: moving at all, a corner in the way, and nearly heading on to the next.
  float walking_s = 32.7f, moving_share = 0.5f, hundred_m = 100.0f;
  float corner_over_deg = 20.0f, next_within_deg = 10.0f;
};

}  // namespace pes::path_step
