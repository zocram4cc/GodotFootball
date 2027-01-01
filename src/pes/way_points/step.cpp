#include "step.hpp"

namespace pes::way_points {
namespace {

float SquaredApart(const Point& a, const Point& b) {
  const float z = a.z - b.z, x = a.x - b.x;
  return z * z + x * x;
}

}  // namespace

void Step(Asks& ask, Point& point, uint8_t& next, float metres, const Numbers& numbers) {
  const uint8_t index = next;
  if (ask.Count() <= index) return;
  const Point& target = ask.At(index);
  const float before = SquaredApart(point, target);
  // The step's length is held against the squared distance, as PES does.
  const bool reached = numbers.reached_m2 > before || metres > before;
  if (reached) ++next;
  ask.Move(point, ask.BearingTo_deg(point, target), metres);
  if (!reached && numbers.reached_m2 > SquaredApart(point, target)) ++next;
}

}  // namespace pes::way_points
