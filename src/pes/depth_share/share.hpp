// How far up the pitch a place is for a side (0x142138FF0, asked by 0x142137F90): 0 at its own goal line, 1 at theirs.
#pragma once
#include "numbers.hpp"

namespace pes::depth_share {

inline float UpShare(float up, float goal_line, const Numbers& n) {
  const float own = -goal_line, none = 0.0f;
  float weighted = none;
  if (!(own >= up)) weighted = !(up >= goal_line) ? (up - own) / (goal_line - own) * n.weight : 1.0f * n.weight;
  else weighted = none * n.weight;
  return (weighted + none + none) / n.weight;
}

}  // namespace pes::depth_share
