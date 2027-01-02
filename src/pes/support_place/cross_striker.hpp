// Is he a striker the team's choice lets go for a cross? Asked before a run is stopped as "not needed for the cross" (stop_list).
#pragma once
#include "../role.hpp"

namespace pes::support_place {

// A byte of the team's; what the coach sets to get it is OPEN.
enum class StrikerChoice : uint8_t { kEvery = 1, kOnlyALoneOne = 3 };

// `place` is his place in the team (0 to 10), `left_out` the place that is not counted as another striker; `role_at(k)` and `on_pitch(k)` tell of place k.
template <typename RoleAt, typename OnPitch>
bool IsStrikerWhoMayGo(int place, int left_out, StrikerChoice choice, RoleAt role_at, OnPitch on_pitch) {
  if (role_at(place) != Role::kStriker) return false;
  if (choice == StrikerChoice::kEvery) return true;
  if (choice != StrikerChoice::kOnlyALoneOne) return false;
  for (int k = 0; k < 11; ++k)
    if (k != left_out && on_pitch(k) && role_at(k) == Role::kStriker) return false;
  return true;
}

}  // namespace pes::support_place
