// One step of a point along a list of way points (0x140597E90): toward the next one, which is done with when the step reaches it.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::way_points {

struct Point {
  float x, y, z;
};

class Asks {
 public:
  virtual uint8_t Count() = 0;                                            // 0x140A6E6B0 of the list
  virtual const Point& At(uint8_t index) = 0;                             // 0x140A76210
  virtual float BearingTo_deg(const Point& from, const Point& to) = 0;   // 0 to 360
  virtual void Move(Point& point, float bearing_deg, float metres) = 0;  // 0x140A8F7C0
};

void Step(Asks& ask, Point& point, uint8_t& next, float metres, const Numbers& numbers);

}  // namespace pes::way_points
