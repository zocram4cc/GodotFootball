// The time PES's scoreboard shows, from its match clock: the builder 0x1420EFEC0 and the half tables it calls (0x1420BE050, 0x1420BE140).
#pragma once

#include <algorithm>

#include "pes/match_frame.hpp"

namespace pes {

struct ShownClock {
  int minute = 0, second = 0;  // of the match
  bool over = false;           // the added time is announced: the scoreboard shows its second panel in place of the clock
  int added_min = -1;          // what the referee announced, -1 before that
};

// Where a period's clock starts (0x1420BE140) and where its regular time ends (0x1420BE050), in minutes of the match.
inline int PeriodStart_min(uint32_t period, bool long_extra_time) {
  switch (period) {
    case 2: case 3: return 45;
    case 4: case 5: return 90;
    case 6: case 7: return 105;
    case 8: case 9: case 10: return long_extra_time ? 120 : 90;
    default: return 0;
  }
}
inline int PeriodEnd_min(uint32_t period) {
  switch (period) {
    case 1: case 2: return 45;
    case 3: case 4: case 8: case 10: return 90;
    case 5: case 6: return 105;
    case 7: return 120;
    default: return 0;
  }
}

inline ShownClock ShownClockOf(const MatchHud& hud) {
  constexpr int kUnits_s = 60, kMinute_s = 60, kMaxAdded_min = 9;  // 0x140A6BD80: the clock counts sixtieths; 0x1420F1750: one digit of added time
  ShownClock shown;
  const bool playing = hud.period <= 9 && hud.period % 2 == 1;  // 0x1420BE780
  const int seconds = int(hud.is_over ? hud.over : hud.clock) / kUnits_s;
  shown.minute = playing && hud.is_over ? PeriodEnd_min(hud.period) : PeriodStart_min(hud.period, hud.long_extra_time);
  if (playing) {
    shown.minute += seconds / kMinute_s;
    shown.second = seconds % kMinute_s;
  }
  shown.over = hud.added_shown;
  if (hud.added_shown) shown.added_min = std::min(int(hud.added) / kUnits_s / kMinute_s, kMaxAdded_min);
  return shown;
}

}  // namespace pes
