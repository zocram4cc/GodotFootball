// Does the ball, soon, go over his head? How high he reaches follows from his height; the ball's flight is looked at for 1.1 s, every sixth of a second.
#pragma once
#include <cstdint>

namespace pes::support_place {

inline float ReachHeightMetres(uint8_t height_cm) { return float(height_cm) * 0.01f / 1.8f * 2.585f + 0.1f; }  // 2.69 m at 180 cm

// `ball_height(frame)` is the ball's height that many frames ahead. `frames_per_second()` is asked anew each time, as PES does.
template <typename BallHeight, typename Step, typename FramesPerSecond>
bool BallGoesOver(float reach_metres, BallHeight ball_height, Step frames_between_looks, FramesPerSecond frames_per_second) {
  constexpr float kAheadSeconds = 1.1f;
  uint8_t frame = 0;  // a byte, as PES counts
  do {
    if (ball_height(frame) > reach_metres) return true;
    frame = uint8_t(frame + frames_between_looks());
  } while (frame <= uint8_t(int64_t(frames_per_second() * kAheadSeconds)));
  return false;
}

}  // namespace pes::support_place
