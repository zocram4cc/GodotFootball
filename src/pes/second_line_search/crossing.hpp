// A mate's way against mine (0x1405A2850): they turn to different sides of the side's heading and cross, and I am the farther from the crossing.
#pragma once

#include "crossing_numbers.hpp"

namespace pes::second_line_search {

struct Point3 {
  float x, y, z;
};

class Crossing {
 public:
  virtual float Heading_deg() = 0;  // 0x140A4F210
  virtual bool IsRunning(bool mate) = 0;
  virtual Point3 MyTarget() = 0;    // 0x140596C30, or 0x1405976D0 else the spot through 0x140596560
  virtual bool BehindTheBall(bool mate, float slack) = 0;
  virtual Point3 Mine() = 0;
  virtual Point3 Mates() = 0;
  virtual Point3 MatesTarget() = 0;  // 0x140A76240
  virtual float Bearing_deg(const Point3& from, const Point3& to) = 0;  // 0 to 360
  virtual float MateBearing_deg() = 0;                                 // 0x140439EF0 from him to his target
  virtual float Difference_deg(float one, float other) = 0;
  virtual bool Cross(Point3& at, const Point3& a, const Point3& b, const Point3& c, const Point3& d) = 0;  // 0x140A90D80
  virtual void Move(Point3& point, float bearing_deg, float metres) = 0;                                  // 0x140A8F7C0
  virtual bool PastTheirLine(float along, float slack) = 0;
  virtual float Pace(float value) = 0;  // 0x14043C430
  virtual float FramesASecond() = 0;
};

bool AMatesWayComesFirst(Crossing& ask, const CrossingNumbers& numbers);

}  // namespace pes::second_line_search
