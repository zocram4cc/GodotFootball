// A spot on the pitch: x along it (toward the goal lines), z across it.
#pragma once

namespace pes::second_line_search {

struct Spot {
  float x, z;
};

// -1 below the middle line, +1 otherwise.
inline float SideOf(float z) { return 0.0f > z ? -1.0f : 1.0f; }

}  // namespace pes::second_line_search
