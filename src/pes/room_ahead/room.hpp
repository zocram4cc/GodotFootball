// How far it is from a point to the edge of the pitch going one way: the room a man has ahead (PES 0x140A4DDC0).
#pragma once

#include "numbers.hpp"

namespace pes::room_ahead {

struct Point {
  float x, y, z;  // m; x along the pitch, z across
};
struct Line {
  Point from, to;
};
// The angles from the point to the pitch's corners, named by the signs of their x and z.
struct Corners {
  float plus_plus, plus_minus, minus_minus, minus_plus;  // degrees
};

inline float WithinATurn(float degrees) {
  if (0.f > degrees) return degrees + kNumbers.turn;
  if (!(degrees < kNumbers.turn)) return degrees - kNumbers.turn;
  return degrees;
}

// Which side of the pitch a way leads to: the one whose two corners it lies between. None for a way that is no number.
inline bool SideAhead(float way, const Corners& to, float half_length, float half_width, Line& side) {
  const float long_ = half_length * kNumbers.stretch, wide = half_width * kNumbers.stretch;
  if (way >= to.plus_plus && to.plus_minus > way) {
    side = {{half_length, 0.f, wide}, {half_length, 0.f, -wide}};
  } else if (way >= to.plus_minus && to.minus_minus > way) {
    side = {{long_, 0.f, -half_width}, {-long_, 0.f, -half_width}};
  } else if (way >= to.minus_minus && to.minus_plus > way) {
    side = {{-half_length, 0.f, -wide}, {-half_length, 0.f, wide}};
  } else if ((way >= to.minus_plus && kNumbers.turn > way) || (to.plus_plus > way && way >= 0.f)) {
    side = {{-long_, 0.f, half_width}, {long_, 0.f, half_width}};
  } else {
    return false;
  }
  return true;
}

}  // namespace pes::room_ahead
