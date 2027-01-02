// How well he is placed for a ball that comes in one way and is to go out another.
#include <algorithm>

#include "../angles.hpp"
#include "error.hpp"

namespace pes::kick_error {
namespace {

using kick::Direction;
using kick::Swing;
constexpr const Numbers::Placing& n = kPes.placing;
using Curve = Numbers::Placing::Curve;

constexpr float kPercent = 100;
// PES mixes in percent, which is another last bit.
float InPercent(float at_0, float at_1, float share) { return (at_1 - at_0) * (share * kPercent) / kPercent + at_0; }
float LessForced(float value, float less, float forced) { return value - forced * kPercent * less / kPercent; }

Curve CurveOf(const Kick& kick) {
  const int swing = int(kick.swing);
  const bool is_middle = kick.swing == Swing::kMiddle, turns = kick::IsTurningHeader(kick.chosen.kind);
  const float forced = ForcedShare(kick);
  switch (WayOf(kick.chosen.direction)) {
    case Way::kAhead: return n.ahead[swing];
    case Way::kAcross: {
      Curve curve = n.across[swing];
      if (is_middle) {
        const Curve& less = n.forced_across;
        curve.at_near = LessForced(curve.at_near, less.at_near, forced), curve.at_middle = LessForced(curve.at_middle, less.at_middle, forced);
        curve.at_far = LessForced(curve.at_far, less.at_far, forced), curve.slow = LessForced(curve.slow, less.slow, forced);
      }
      if (kick.swing != Swing::kHeader) return curve;
      if (turns && kick.chosen.direction >= Direction::kPlus90) return n.turning_across;
      curve.at_far = curve.at_far - Clamped(Hampered(kick), n.header_hampered.from, n.header_hampered.to) * n.header_far_hampered;
      return curve;
    }
    default: {
      Curve curve = n.backwards[swing];
      if (is_middle) curve.at_near = curve.at_middle = curve.at_far = curve.slow = LessForced(curve.slow, n.forced_backwards, forced);
      if (turns) curve.at_near = curve.at_middle = curve.at_far = curve.slow = n.turning_backwards;
      return curve;
    }
  }
}

float At(const Curve& curve, float angle) {
  const float angles[] = {-curve.far, -curve.middle, -curve.near, curve.near, curve.middle, curve.far};
  const float qualities[] = {curve.at_far, curve.at_middle, curve.at_near, curve.at_near, curve.at_middle, curve.at_far};
  constexpr int kLast = 5;
  if (angle < angles[0] || angle > angles[kLast]) return curve.at_far;
  if (angle != angle) return 1;  // PES finds no piece of the curve
  int piece = 0;
  while (piece < kLast - 1 && angle > angles[piece + 1]) ++piece;
  return InPercent(qualities[piece], qualities[piece + 1], Rise(angle, {angles[piece], angles[piece + 1]}));
}

// From where the ball comes to where it is to go, on his body; the signs are those of a kick with the right foot.
float AngleBetweenWays(const Kick& kick) {
  float comes = Signed(Wrapped(kick.ball_bearing_next + kHalfTurn) - Wrapped(kick.facing)), goes = Signed(kick.bearing - Wrapped(kick.facing));
  if (kick.with_left) comes = -comes, goes = -goes;
  return Signed(Wrapped(comes) - Wrapped(goes));
}

float OfAngle(const Kick& kick) {
  const float less = Rise(kick.ball_hop, n.height) * n.less_for_height;
  const float fast = Rise(kick.meeting_flat, {n.meeting_from - less, n.meeting_to - less});
  const float angle = AngleBetweenWays(kick);
  const bool has_no_curve = kick.swing == Swing::kBrokenOff || WayOf(kick.chosen.direction) == Way::kNone;
  if (has_no_curve) return (1 - fast) + (angle > 0 ? 0 : fast);  // PES looks into an empty table
  const Curve curve = CurveOf(kick);
  return (1 - fast) * curve.slow + fast * At(curve, angle);
}

float OfHeight(const Kick& kick) {
  const auto& high = n.by_height[std::min(int(kick.swing), 3)];
  const Band& bands = kick.swing < Swing::kHeader ? n.foot_bands : n.head_bands;
  const float band = float(kick.chosen.height_band);
  if (band < bands.from) return InPercent(1, high.middle, band > 0 ? band / bands.from : 0);
  return InPercent(high.middle, high.high, Rise(band, bands));
}

float OfRunning(const Kick& kick) {
  float speed = kick.running;
  if (speed > n.runs_from && kick.part != kick::Part::kInstep && kick.part != kick::Part::kFalling && !kick::IsHeader(kick.part))
    speed = kick.sprint * n.runs_sprinting * 0.01f + n.runs_from;
  if (speed < n.slow_until) return InPercent(1, n.while_running, Rise(speed, {0, n.slow_until}));
  return InPercent(1, n.while_sprinting, Rise(speed, {n.slow_until, n.sprinting_from}));
}

}  // namespace

float PlacingOf(const Kick& kick) {
  const float awkward = kick::IsStretchedKind(kick.chosen.kind) || kick::IsSidewaysKind(kick.chosen.kind) ? n.awkward : 1;
  return OfRunning(kick) * OfHeight(kick) * OfAngle(kick) * awkward;
}

}  // namespace pes::kick_error
