#include "openness.hpp"

#include <cmath>

namespace pes::pass_openness {

float Ramp(float value, float from, float to) {
  if (from > value) return 0;
  return value >= to ? 1.0f : (value - from) / (to - from);
}

float OffBy(float from, float to) {
  constexpr float kHalf = 180, kTurn = 360;
  float d = from - to;
  if (float(std::abs(double(d))) > kHalf) d -= (0.0f > d ? -1.0f : 1.0f) * kTurn;
  return float(std::abs(double(d)));
}

int KindByTeamWay(float off, const Numbers& n) {
  if (n.ahead >= off) return 0;  // NaN goes on
  return n.sideways >= off ? 2 : 1;
}

int KindByHisWay(float off, const Numbers& n) {
  if (n.ahead >= off) return 3;
  return n.sideways >= off ? 4 : 5;
}

float AgainstTheBall(float off, const Numbers& n) {
  if (n.with_the_ball > off) return 1;
  return off >= n.against_the_ball ? 0.0f : (off - n.against_the_ball) / (n.with_the_ball - n.against_the_ball);
}

float PasserFactor(float ability, bool ordered, const Numbers& n) {
  float part = 1;
  if (ordered) part = 0;
  else if (!(n.passing_from >= ability)) part = ability >= n.passing_full ? 0.0f : (ability - n.passing_full) / (n.passing_from - n.passing_full);
  return part * n.passing_takes + (1 - n.passing_takes);
}

int Band(float open, const Numbers& n) {
  if (n.band1 > open) return 0;
  if (n.band2 > open) return 1;
  if (n.band3 > open) return 2;
  if (n.band4 > open) return 3;
  return n.band5 > open ? 4 : 5;
}

}  // namespace pes::pass_openness
