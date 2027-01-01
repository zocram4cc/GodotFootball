// Which first touch is left when the turn to its point is too far (0x1409FBCE0). No address of PES's here. Metres, degrees.
#pragma once
#include <cstdint>

namespace pes::first_touch_turn {

struct Numbers {
  float slow_ball_squared = 14.062501907348633f;  // a ball slower over the ground is not asked about
  float moving_ahead = 45;                        // he goes within this of where he faces, and
  float fast_squared = 2361.9599609375f;          // this fast (PES's unit, OPEN): the narrower of the two turn limits
  int32_t kind_forced = 4, kind_one_touch = 3, kind_control = 0;
};

inline constexpr Numbers kPes{};

// The kinds of ball event that keep a man of the event's own side out.
inline bool KeepsTheSideOut(uint32_t event) { return event - 1 <= 2 || event == 16; }
inline bool AsksNobody(uint32_t event) { return event - 6 <= 1; }

// `touch` is changed only when the turn is over the limit, or when the kind asked for is the forced one.
inline void Left(int32_t& touch, int32_t asked, float turn, float limit, const Numbers& n = kPes) {
  if (turn > limit) {
    touch = n.kind_control;
    return;
  }
  if (asked == n.kind_forced) touch = n.kind_one_touch;
}

}  // namespace pes::first_touch_turn
