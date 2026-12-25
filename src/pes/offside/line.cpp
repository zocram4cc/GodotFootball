// Every number is PES's (0x14045CF30, 0x140A7B7A0), in metres.
#include "line.hpp"

#include <algorithm>
#include <cmath>

namespace pes::offside {
namespace {

float Radius(Part part) {
  switch (part) {
    case Part::kTrunk: return 0.15f;
    case Part::kArm: return 0.06f;
    case Part::kToe: return 0.1f;
    default: return 0;
  }
}

constexpr float kAllowed_m = 0.15f, kAllowedForArms_m = 0.3f;
constexpr float kTight_m = 1.0f, kFar_m = 4.0f;

}  // namespace

float Hindmost(std::span<const BodyPoint> man, float forward) {
  float hindmost = man[0].at.x * forward;
  for (const BodyPoint& p : man.subspan(1)) hindmost = std::min(hindmost, (forward * -Radius(p.part) + p.at.x) * forward);
  return hindmost;
}

float OffsideLine(std::span<const float> hindmost, float half_length, float ball_x, float forward) {
  float last = 0, last_but_one = 0;
  for (const float man : hindmost) {
    if (man < last) last_but_one = last, last = man;
    else if (man < last_but_one) last_but_one = man;
  }
  if (hindmost.size() < 2) last_but_one = -half_length;
  const float line = std::min(last_but_one, ball_x * forward);
  return (std::abs(line) > half_length ? -half_length : std::min(line, 0.0f)) * forward;
}

Attacker MeasureAttacker(std::span<const BodyPoint> man, float line, float forward) {
  Place foremost = man[0].at;
  float surface = 0;
  bool is_arm = false;
  for (const BodyPoint& p : man.subspan(1)) {
    if (!(p.at.x * forward > foremost.x * forward)) continue;
    foremost = p.at;
    if (p.part == Part::kHand) is_arm = true;  // PES leaves the surface of the part before it
    else surface = Radius(p.part);
    if (p.part == Part::kArm) is_arm = true;
    if (p.part == Part::kToe) is_arm = false;
  }
  const float distance = std::abs(foremost.x - line);
  if (forward * foremost.x + surface > forward * line + (is_arm ? kAllowedForArms_m : kAllowed_m))
    return {foremost, distance < kTight_m ? kTight : distance <= kFar_m ? kBeyond : kFar};
  return {foremost, distance < kTight_m ? kLevel : kOnside};
}

}  // namespace pes::offside
