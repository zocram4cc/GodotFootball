#pragma once
#include <cstdint>

namespace pes::renew_action {

struct Numbers {
  float pace_m_s = 0.6944444179534912f;
  float off_heading_degrees = 22.0f;  // one of the two directions is this far off the team's heading
  float turned_degrees = 10.0f;       // he faces at least this far from the way out from the ball
  float renew_after_s = 0.25f;
  int32_t any_way_kind = 3;           // +0x878 of the state: the directions are not asked
  int32_t held_first = 29, held_count = 3;  // the actions that have to have run for a while
  int32_t refusing = 4;               // +0x1978 of the state
};

}  // namespace pes::renew_action
