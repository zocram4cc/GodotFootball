// Whether a man can meet the ball in a penalty area in the coming ticks: the forecast is walked tick by tick, balls outside the area or below
// the height asked for are passed over, and the first ball that the weighing (0x140587100) accepts answers yes. The weighing writes which.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"
#include "pitch_parts.hpp"

namespace pes::lanes {

template <typename W>
bool MeetInArea(W& w, const Numbers& n = kNumbers) {
  const bool settled = w.ask_first();  // 0x140587920, which may settle the question: then its answer stands
  if (w.flagged()) return settled;
  w.prepare();
  for (int32_t i = int32_t(w.first_offset()); i < w.ticks_limit(); ++i) {
    const int32_t tick = w.first_tick() + i;
    if (tick >= int32_t(n.last_ball_tick)) break;
    const float* ball = w.ball_there(uint32_t(tick));
    const Pitch& pitch = w.pitch();
    if (pitch.area_x + n.past_area_line_m > std::fabs(ball[0])) continue;
    if (std::fabs(ball[2]) > pitch.area_half) continue;
    const bool high_only = w.high_balls_only();
    const float height = w.height(uint32_t(tick));
    if (w.least_height(n.height_kind) > height) continue;
    if (high_only && w.man_size() * n.high_share > height) continue;
    if (w.plain_touch(uint32_t(tick), n.touch_action)) {
      if (w.flagged()) return false;
      continue;
    }
    const bool accepted = w.weigh();
    const bool stop = w.flagged();
    if (!accepted) {
      if (stop) return false;
      continue;
    }
    if (stop) return true;
  }
  return false;
}

}  // namespace pes::lanes
