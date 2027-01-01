// The point before it is turned to the man's facing.
#pragma once

#include "numbers.hpp"

namespace pes::side_point {

struct Offset {
  float x, y, z;
};

// `right` picks the side: one way across or the other (which is which in PES is OPEN).
inline Offset Of(float height, bool right) {
  return {height * kNumbers.ahead, height * kNumbers.up, height * (right ? kNumbers.aside : -kNumbers.aside)};
}

}  // namespace pes::side_point
