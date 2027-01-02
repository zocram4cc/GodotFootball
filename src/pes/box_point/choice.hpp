// 0x1406192D0: of the places the analysis offers, the best one no man stands on or in the way of. Rules of one place.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::box_point {

struct Spot {
  float x, y, z;
};

// The field's measures PES keeps at [match +0x2AA8] (names OPEN beyond their use).
struct Area {
  float ball_deep_x;   // +0x10, less 4: the ball comes from beyond this
  float half_width;    // +0x14
  float line_x;        // +0x18
  float ball_wide_z;   // +0x1C: and from nearer the middle than this
};

inline float SquaredGround(const Spot& a, float x, float z) {
  const float dx = x - a.x, dz = z - a.z;
  return dz * dz + dx * dx;
}

// `toward` is +1 or -1, the way the team plays.
inline bool InTheArea(const Numbers& n, const Area& area, float toward, const Spot& place) {
  return !(area.line_x - n.box_margin_m > toward * place.x) && !(std::fabs(place.z) > area.half_width + n.side_margin_m);
}

inline bool CanBeReached(const Numbers& n, const Area& area, float toward, const Spot& man, const Spot& ball, const Spot& place) {
  if (n.from_ball_across_m > std::fabs(place.z - ball.z)) return false;
  // Near the area's line, not a place behind him.
  const float depth = toward * place.x;
  if (area.line_x + 1.0f > depth && toward * man.x > depth) return false;
  return true;
}

// Kept up to date over the places: the higher score, then the nearer one.
struct Best {
  Spot spot{0.0f, -1.0f, 0.0f};  // y below the ground: none found
  float score = 0.0f;
  float reach_squared = 10000.0f;

  void Offer(const Spot& place, float its_score, float its_reach_squared) {
    if (its_score > score || (its_score == score && reach_squared > its_reach_squared)) {
      spot = place;
      score = its_score;
      reach_squared = its_reach_squared;
    }
  }
  bool Found() const { return !(0.0f > spot.y); }
};

}  // namespace pes::box_point
