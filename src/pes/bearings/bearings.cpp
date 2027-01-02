#include "bearings.hpp"

#include <array>

namespace pes::bearings {
namespace {

constexpr float kBeyondSmall = 0.4375f, kBeyondMiddle = 1.1875f, kBeyondLarge = 2.4375f;  // where the next stretch of the arc tangent begins

// PES's table is the sine to six decimals, 0 to 90 degrees in 512 steps: made here, the same to the bit.
const std::array<float, kSinesInAQuarterTurn + 1> kSines = [] {
  std::array<float, kSinesInAQuarterTurn + 1> table{};
  for (int i = 0; i <= kSinesInAQuarterTurn; ++i)
    table[i] = float(std::round(std::sin(i * 3.14159265358979323846 / (2 * kSinesInAQuarterTurn)) * 1e6) / 1e6);
  return table;
}();

float Into0To360(float degrees) {
  if (0.0f > degrees) return degrees + kFullTurn_deg;
  return degrees >= kFullTurn_deg ? degrees - kFullTurn_deg : degrees;
}
float Into180(float degrees) {
  if (!(std::fabs(degrees) > kHalfTurn_deg)) return degrees;
  return degrees - (0.0f > degrees ? -1.0f : 1.0f) * kFullTurn_deg;
}

}  // namespace

float ArcTangentOf(float tangent) {
  constexpr ArcTangent n;
  const float size = std::fabs(tangent);
  if (size < kBeyondSmall) return tangent - tangent * tangent * n.third * tangent;
  float middle, off;
  if (size >= kBeyondLarge) middle = kQuarterTurn_rad, off = -1.0f / size;
  else if (size >= kBeyondMiddle) middle = n.at_large, off = (size - n.large) / (size * n.large + 1.0f);
  else middle = n.at_middle, off = (size - n.middle) / (size + n.middle);
  const float angle = middle - (off * off * n.third * off - off);
  return std::signbit(tangent) ? -angle : angle;
}

float AngleOf(float along, float across) {
  if (across == 0.0f) return along > 0.0f ? kQuarterTurn_rad : -kQuarterTurn_rad;
  const float angle = ArcTangentOf(along / across);
  if (!(0.0f > across)) return angle;
  return 0.0f > along ? angle - kHalfTurn_rad : angle + kHalfTurn_rad;
}

float SumOfBearing(float from_along, float from_across, float to_along, float to_across) {
  if (to_across == from_across && to_along == from_along) return 0.0f;
  float angle = AngleOf(to_along - from_along, to_across - from_across);
  if (0.0f > angle) angle += kFullTurn_rad;
  return angle * kDegreesPerRadian;
}
float Bearing(float from_along, float from_across, float to_along, float to_across) {
  return Into0To360(SumOfBearing(from_along, from_across, to_along, to_across));
}

float TurnBetween(float from, float to) { return Into180(Into0To360(to) - Into0To360(from)); }
float Apart(float other, float bearing) { return std::fabs(Into180(bearing - Into0To360(other))); }
float ApartFrom(float bearing, float other) { return std::fabs(Into180(Into0To360(other) - bearing)); }

float StepAlong(float bearing, float length) {
  // PES takes 0 as 360.
  bearing = 0.0f < bearing ? (bearing >= kFullTurn_deg ? bearing - kFullTurn_deg : bearing) : bearing + kFullTurn_deg;
  float sign = 1.0f;
  if (bearing >= kHalfTurn_deg) bearing -= kHalfTurn_deg, sign = -1.0f;
  if (bearing >= kQuarterTurn_deg) bearing = kHalfTurn_deg - bearing;
  const float place = bearing / kQuarterTurn_deg * float(kSinesInAQuarterTurn);
  // PES multiplies by a 1 or -1 it holds in a register, so a length that is no number keeps its sign; a compiler negates it instead.
  const float signed_length = std::isnan(length) ? length + length : sign * length;
  const int step = int(place);
  if (unsigned(step) >= unsigned(kSinesInAQuarterTurn)) return signed_length;
  const float beyond = place - float(step);
  return ((1.0f - beyond) * kSines[step] + beyond * kSines[step + 1]) * signed_length;
}

}  // namespace pes::bearings
