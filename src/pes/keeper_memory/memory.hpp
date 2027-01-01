// Small pieces of the goalkeeper's memory and of angles (PES's). No address of PES's here.
#pragma once

namespace pes::keeper_memory {

inline float InACircle(float degrees) {
  if (0 > degrees) return degrees + 360.0f;
  return degrees >= 360.0f ? degrees - 360.0f : degrees;
}

// An answer worked out once a frame and repeated for the rest of it. `work` gives the yes-or-no and may change `ticks`.
template <class Work>
bool OnceAFrame(int& ticks, int now, int& kept_frame, int& kept_ticks, unsigned char& kept_answer, Work work) {
  if (kept_frame != now) {
    kept_answer = work();
    kept_frame = now;
    kept_ticks = ticks;
  }
  ticks = kept_ticks;
  return kept_answer != 0;
}

}  // namespace pes::keeper_memory
