// What PES's zone round a man says of the place he will be in, so many ticks ahead at his speed now. 0x140699820's answer is OPEN.
#pragma once
#include <cstdint>

namespace pes::zone_ahead_of_man {

template <typename He>
uint64_t AskTheZoneAhead(He& he, uint64_t ticks) {
  he.TakeHisView();
  const float ahead = float(ticks);
  const auto position = he.Position(), velocity = he.Velocity();
  he.Point() = {ahead * velocity.x + position.x, ahead * velocity.y + position.y, ahead * velocity.z + position.z};
  he.MakeTheAreas();
  he.BuildTheZone();
  return he.JudgeTheZone();
}

}  // namespace pes::zone_ahead_of_man
