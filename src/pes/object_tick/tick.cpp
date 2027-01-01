// 0x14050C3E0.
#include "tick.hpp"

namespace pes::object_tick {

void Step(Match& match, Object& object) {
  constexpr uint32_t kStill = 1u << 2 | 1u << 6 | 1u << 9 | 1u << 10;  // play states in which it does nothing
  match.First();
  const uint32_t state = uint32_t(match.PlayState());
  if (state > 10 || !(kStill >> state & 1)) {
    if (object.u9C != 0) match.Rule50B490();
    const bool due = match.Rule50B9B0();
    if (due || object.uDC != 0) {
      object.uD0 = 0;
      object.uD8 = 0;
      object.uDC = 0;
      match.Rule50EEE0();
    }
  }
  Shown& shown = *object.shown;
  if (object.u0C != 0) {
    shown.u6C = object.u6C;
  } else if (object.u10 != 0) {
    shown.u6C = object.u28;
  }
  shown.u74 = object.u0C;
  shown.u70 = object.u10;
  shown.u78 = object.u40;
}

}  // namespace pes::object_tick
