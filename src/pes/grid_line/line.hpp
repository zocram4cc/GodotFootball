// The cells of the pitch's 104 by 68 grid that the line between two places runs through (0x140A77960), each given to a visitor.
#pragma once

#include <cmath>
#include <cstdint>

namespace pes::grid_line {

inline constexpr int32_t kColumns = 104, kLastColumn = 103, kLastRow = 67;

struct Grid {
  float offset_x, offset_z, cell_x, cell_z;
};

inline int32_t CellOf(float at, float cell, int32_t last) {
  if (0.0f > at) return 0;
  const int32_t n = int32_t(at / cell);
  return n > last ? last : n;
}

template <typename Visit>
void Walk(const Grid& g, float from_x, float from_z, float to_x, float to_z, Visit visit) {
  int32_t i = CellOf(g.offset_x + from_x, g.cell_x, kLastColumn), j = CellOf(g.offset_z + from_z, g.cell_z, kLastRow);
  const int32_t i1 = CellOf(g.offset_x + to_x, g.cell_x, kLastColumn), j1 = CellOf(g.offset_z + to_z, g.cell_z, kLastRow);
  const int32_t rows = j1 - j, columns = i1 - i;
  const int32_t step_z = rows < 0 ? -1 : 1, step_x = columns < 0 ? -1 : 1;
  int32_t down = int32_t(std::fabs(float(rows))), across = int32_t(std::fabs(float(columns)));
  int32_t scale = 2;
  // A line one cell off straight turns over half way.
  if ((down == 1 && across >= 4) || (across == 1 && down >= 4)) scale = (down > across ? down : across) / 2;
  down *= scale;
  across *= scale;
  visit(j * kColumns + i);
  if (down > across) {
    int32_t error = scale * across - down;  // across and down are already scaled: PES's own
    while (j != j1) {
      if (i != i1 && error >= 0) i += step_x, error -= down;
      j += step_z;
      error += across;
      visit(j * kColumns + i);
    }
  } else {
    int32_t error = scale * down - across;
    while (i != i1) {
      if (j != j1 && error >= 0) j += step_z, error -= across;
      i += step_x;
      error += down;
      visit(j * kColumns + i);
    }
  }
}

}  // namespace pes::grid_line
