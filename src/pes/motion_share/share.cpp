#include "share.hpp"

#include <cmath>

namespace pes::motion_share {

float WrappedTwice(float degrees) {
  constexpr float kTurn = 360;
  for (int twice = 0; twice < 2; ++twice) {
    if (0.0f > degrees) degrees += kTurn;
    else if (degrees >= kTurn) degrees -= kTurn;
  }
  return degrees;
}

float OffBy(float from, float to) {
  constexpr float kHalf = 180, kTurn = 360;
  float d = from - to;
  if (float(std::abs(double(d))) > kHalf) d -= (0.0f > d ? -1.0f : 1.0f) * kTurn;
  return float(std::abs(double(d)));
}

float OfTheJob(float off, const Numbers& n) {
  float part = 1;
  if (!(n.near_full >= off)) part = off >= n.near_none ? 0.0f : (off - n.near_none) / (n.near_full - n.near_none);
  return part * n.job_part + n.job_base;
}

}  // namespace pes::motion_share
