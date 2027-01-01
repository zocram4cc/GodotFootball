#include "edges.hpp"

#include <cmath>

namespace pes::between_the_edges {

float From(float edge, float bearing) {
  constexpr float kHalf = 180, kTurn = 360;
  float d = edge - bearing;
  if (float(std::abs(double(d))) > kHalf) d -= (0.0f > d ? -1.0f : 1.0f) * kTurn;
  return d;
}

bool IsBetween(float one, float other, const Numbers& n) {
  if (other * one > 0.0f) return false;
  return !(float(std::abs(double(one))) + float(std::abs(double(other))) >= n.opening);
}

}  // namespace pes::between_the_edges
