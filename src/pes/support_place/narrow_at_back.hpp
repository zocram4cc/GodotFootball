// With the ball out wide and deep in his own half, a man's place is drawn in towards the middle (0x1406315B0 asks): fully inside `post_width` when the ball
// is 6 m or more behind his box line (towards his goal), free again from 16 m, evenly between.
#pragma once
#include <cmath>

namespace pes::support_place {

// `ball_ahead` is the ball's x times the way of the attack. Writes nothing when there is no limit.
inline void NarrowAtTheBack(float ball_ahead, float box_line, float wide_width, float narrow_width, float& z) {
  const float from = 6.0f - box_line, to = 16.0f - box_line;
  float share = 0;
  if (!(from >= ball_ahead)) {  // a ball that is nowhere goes this way too, and then nothing is drawn in
    if (ball_ahead >= to) return;
    share = (ball_ahead - from) / (to - from);
    if (share >= 1.0f) return;
  }
  const float limit = (wide_width - narrow_width) * (share * 100.0f) / 100.0f + narrow_width;
  if (std::fabs(z) > limit) z = (0 > z ? -1.0f : 1.0f) * limit;
}

}  // namespace pes::support_place
