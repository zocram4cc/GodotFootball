// Which of a carrier's thoughts he thinks this time (0x142117370). Not all every time: a round of one, two or three steps.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::thoughts_due {

struct Round {
  uint8_t kind, step;
  uint8_t unknown_2[2];
  int32_t due;  // a bit each
};

inline void StartOver(Round& round, bool fresh, const Numbers& n) {
  if (!fresh && (round.due & n.again) == 0 && round.due != 0) return;
  round.kind = 1;
  round.step = 0;
  round.due = 0;
}

// Kind 0 and 1: everything each time. Kind 2: in two steps. Any other: in three. Past the last step nothing is due.
inline void NextStep(Round& round, const Numbers& n) {
  const uint8_t kind = round.kind, step = round.step;
  round.due = 0;
  if (kind == 0 || kind == 1)
    round.due = n.all;
  else if (kind == 2 && step < 2)
    round.due = n.slow[step];
  else if (kind != 2 && step < 3)
    round.due = n.slowest[step];
  round.step = uint8_t(step + 1);
}

}  // namespace pes::thoughts_due
