// 0x14092ED30: a computer's man does not think every tick. Free of PES's memory.
#pragma once

namespace pes::run_target {

// The match's state and, in state 2, its kind of restart.
struct Now {
  int state, restart;
  bool taker_known;  // match +0x133F
  int taker;         // match +0x1340
  int step;          // match +0x1554
  int since;         // 0x140A51320: ticks, INF since the last turn of events
  int frames;        // a second
  int man;
};

// Ticks between two thoughts: 5/48 of a second when it matters, five seconds when he only waits.
inline int Period(const Now& now) {
  const int quick = int(unsigned(now.frames * 5) / 48u), slow = now.frames * 5;
  if (now.state == 3) return now.step == 3 && now.since < now.frames * 3 ? quick : slow;
  if (now.state != 2) return quick;
  switch (now.restart) {
    case 1: return quick;
    case 3: return now.taker_known && now.taker == now.man ? quick : slow;
    case 4: return now.step == 2 ? quick : slow;
    case 5: return quick;
    default: return slow;
  }
}

// His turn comes every period, men spread over its ticks. `at_once` is what asks for a thought regardless.
inline bool ThinksNow(const Now& now, bool at_once) {
  const int period = Period(now), past = now.since - 1;
  return at_once || (past > 0 && now.man % period == past % period);
}

}  // namespace pes::run_target
