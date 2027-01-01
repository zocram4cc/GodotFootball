// The numbers of 0x142127FF0, as PES has them.
#pragma once
#include <cstdint>

namespace pes::choose_receiver {

struct Numbers {
  int skill = 12, fit_is = 11;                // OPEN: the skill, and what 0x142118D20 answers for a man who may be played to
  uint8_t skill_adds = 20, ability_high = 75;  // of the passer's byte at +0x1B
  float least = 5.0f, most = 20.0f, most_near_goal = 15.0f, near_goal_over = 100.0f;  // of the man's record, +0xEC and +0xE8; OPEN units
  int near_goal_kind = 3;
  float pressed_over = 15.0f, cone_pressed_deg = 60.0f, cone_deg = 80.0f, cone_wide_deg = 135.0f;
  float close_m = 10.0f, middling_m = 15.0f;
  float marker_least_m2 = 5.0f, marker_slack_m2 = 2.0f, crowd_within_m2 = 10.0f;
  uint32_t crowd = 3;
};
inline constexpr Numbers kPes{};

}  // namespace pes::choose_receiver
