// What a man does in his team's line-up, by the numbers PES uses during a match.
#pragma once
#include <cstdint>

namespace pes {

enum class Role : int32_t {
  kGoalkeeper = 0,
  kCentreBack,
  kFullBack,
  kDefensiveMidfielder,
  kCentralMidfielder,
  kSideMidfielder,
  kAttackingMidfielder,
  kSecondStriker,
  kWinger,
  kStriker,
};

}  // namespace pes
