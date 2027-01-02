// Is a point between two edge directions, with nothing of the man's across the way (0x1405BBE60, asked by 0x1405BA6B0). Degrees.
#pragma once

namespace pes::between_the_edges {

struct Numbers {
  float opening = 180;  // the two edges' sides together stay below this
  float faces = 90;     // 0x1404583B0 of two of the object's values (OPEN)
};
inline constexpr Numbers kPes{};

}  // namespace pes::between_the_edges
