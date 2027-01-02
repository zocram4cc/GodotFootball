#include "limits.hpp"

#include <cmath>

namespace pes::line_limits {

float DrawnBack(float value, float limit, float ball_up, float box_line, const Numbers& n) {
  const float middle = n.from - box_line, deep = -box_line - n.near_our_box;
  float part = 1;
  if (!(deep >= ball_up)) part = ball_up >= middle ? 0.0f : (ball_up - middle) / (deep - middle);
  part *= n.pulls;
  return part * 100 * (value - limit) / 100 + limit;
}

float Within(float value, float place, float far) {
  if (!(float(std::abs(double(place - value))) > far)) return value;
  return (0.0f > value - place ? -1.0f : 1.0f) * far + place;
}

}  // namespace pes::line_limits
