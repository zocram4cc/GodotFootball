// A point set off from another by two lengths along and across a heading (0x1405BC000).
#pragma once

#include "numbers.hpp"

namespace pes::offset_by_heading {

struct Point {
  float x, y, z;
};

class Asks {
 public:
  virtual float Heading_deg() = 0;                            // 0x1404BEF30
  virtual float Part(float angle_deg, float length) = 0;      // 0x140A92C80
  virtual void Adjust(Point& offset) = 0;                     // 0x140591A10
};

Point PlaceOffset(Asks& ask, float along, float across, const Point& from, const Numbers& numbers);

}  // namespace pes::offset_by_heading
