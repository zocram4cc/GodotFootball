// PES's verdict 0, 1, 2 or 3 about a man's phase of play (0x1405BB1E0). OPEN: what the numbers mean to its caller 0x1405BC1F0. A young event
// holds it at 1; so does, early in the possession, fewer than two of his side beyond the aim point; a man in action 17 gets 3 against a holder
// of the other side or a loose ball.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::phase_verdict {

// World: see pes_adapter.cpp.
template <typename World>
uint32_t Verdict(World& he, const Numbers& n = {}) {
  if (he.IsSettledAlready()) return 2;
  he.LooksUpHisSide();
  const uint64_t event = he.Event(n.event_asked);
  if (he.EventKind(event) != n.event_none) {
    uint32_t held = 0;
    const uint32_t type = he.EventType(event);
    if (type == n.event_type_seconds_34 || type == n.event_type_seconds_14) {
      float seconds;
      if (type == n.event_type_seconds_14) {
        he.AsksTheRate();
        seconds = he.SettingShort();
      } else {
        he.AsksTheWholeRate();
        seconds = he.SettingLong();
      }
      held = uint32_t(uint64_t(he.TicksPerSecond() * seconds + n.round));
    }
    if (he.SinceRestart() < held) return 1;
  }
  const uint32_t possessed = he.Possessed();
  const int holder = he.Holder();
  const float early = he.SettingEarly();
  if (possessed < uint32_t(uint64_t(he.TicksPerSecond() * early + n.round))) {
    const float direction = he.Direction();
    int beyond = 0;
    for (int i = 0; i < n.men; ++i) {
      const int mate = he.FirstOfHisSide() + i;
      if (mate == holder) continue;
      if (!(0.0f > he.BeyondTheAim(mate) * direction)) ++beyond;
    }
    if (beyond < n.behind_at_least) return 1;
  }
  if (he.HisAction() != n.action_17) return he.Asks(n.asked_4) ? 1 : 0;
  if (he.TeamSwitch255()) return 1;
  if (he.PlaceFlag() != 0) return 1;
  if (static_cast<unsigned>(holder) > 21) return 3;
  return he.IsOfHisSide(holder) ? 1 : 3;
}

}  // namespace pes::phase_verdict
