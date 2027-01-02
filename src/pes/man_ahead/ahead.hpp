// Where will this man be in so many ticks (0x140597FF0)? Straight on at his speed; a man PES moves step by step (0x140A6E6B0) also gathers
// speed, from one pace to the next, up to the pace his body kind gives, and PES moves him every second tick.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::man_ahead {

// World: see pes_adapter.cpp.
template <typename World>
void Project(World& he, uint32_t ticks, const Numbers& n = {}) {
  const float heading = he.HeadingDeg(n.kmh_share);
  float speed = he.Speed(n.kmh_share);
  he.StartsWhereHeStands();
  if (!he.IsMovedStepByStep()) {
    he.MovesStraight(heading, float(uint64_t(ticks)) * speed);
    return;
  }
  he.LooksUpHowHeSteps();
  const auto per_tick = [&](float metres_per_hour) { return metres_per_hour / (he.TicksPerSecond() * n.seconds_per_hour); };
  const float walk = per_tick(n.walk_m_h);
  const float jog = per_tick(n.jog_m_h);
  const float run = per_tick(n.run_m_h);
  const float sprint = per_tick(n.sprint_m_h);
  const int kind = he.BodyKind();
  const float top = kind == 1 ? walk : kind == 2 ? jog : kind == 3 ? run : kind == 4 ? sprint : 0.0f;
  for (uint32_t step = ticks >> 1; step != 0; --step) {
    const float second = he.TicksPerSecond();
    float over = float(uint64_t(uint32_t(int64_t(second * n.gather_s + n.round))));
    float gain;
    if (speed >= run) {  // a speed that is not a number takes the slow branch, as PES's
      gain = sprint - run;
    } else if (speed >= jog) {
      gain = run - jog;
    } else {
      gain = jog - walk;
      over = float(uint64_t(uint32_t(int64_t(he.TicksPerSecond() * n.gather_slow_s + n.round))));
    }
    if (top > speed) speed += gain / over * float(n.ticks_per_step);
    he.Steps(speed * float(n.ticks_per_step));
  }
}

}  // namespace pes::man_ahead
