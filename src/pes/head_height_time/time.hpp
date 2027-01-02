// When the ball comes down to where a man could head it (PES's rule). No address of PES's here; `Ball` is what pes_adapter.cpp shows of it.
#pragma once

namespace pes::head_height_time {

struct Numbers {
  float height_m_per_cm = 0.009999999776482582f;  // of his height
  float usual_height_m = 1.7999999523162842f;     // a man of this height reaches ...
  float usual_reach_m = 2.5850000381469727f;      // ... this high
  int ticks_looked = 250;
};
inline constexpr Numbers kPes;

inline float ReachOf(int height_cm, const Numbers& n = kPes) { return float(height_cm) * n.height_m_per_cm / n.usual_height_m * n.usual_reach_m; }

// A ball on its way up below his reach: the first tick at which it is coming down within it (0: none). Any other ball: PES's own answer.
template <class Ball>
int TickItCanBeHeaded(Ball& ball, float reach, const Numbers& n = kPes) {
  if (0 >= ball.RiseNow() || ball.HeightNow() > reach) return ball.TickItDropsTo(reach);
  for (int tick = 0; tick < n.ticks_looked; ++tick) {
    if (ball.HeightAt(tick) > reach) continue;
    if (ball.RiseAt(tick) < 0) return tick;
  }
  return 0;
}

}  // namespace pes::head_height_time
