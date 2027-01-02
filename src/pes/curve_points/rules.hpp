// How a curve of several pieces becomes at most 20 points: the ends of the pieces, and between them only where it bends. Lengths in metres,
// bearings in degrees.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::curve_points {

// Into how many parts a long piece is looked at: none for a short one.
inline int Parts(float length) {
  const Numbers& n = kNumbers;
  if (!(length > n.cut_from_m)) return 0;
  int parts = 2;
  if (length * n.first_half > n.step_m) {
    do ++parts;
    while (length / float(parts) > n.step_m);
  }
  return parts - 1;
}

inline float Once(float bearing) {
  if (0.f > bearing) return bearing + 360.f;
  if (!(bearing < 360.f)) return bearing - 360.f;
  return bearing;
}

inline bool Bends(float way_of_piece, float way_to_step) {
  float turn = Once(way_to_step) - Once(way_of_piece);
  if (std::abs(turn) > 180.f) turn -= (0.f > turn ? -1.f : 1.f) * 360.f;
  return std::abs(turn) > kNumbers.turn_deg;
}

}  // namespace pes::curve_points
