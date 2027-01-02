// To which side a kick goes wrong.
#include <algorithm>
#include <cmath>

#include "../angles.hpp"
#include "error.hpp"

namespace pes::kick_error {
namespace {

using kick::Direction;
using kick::Part;
using kick::Style;
using kick::Swing;
constexpr const Numbers::Sides& n = kPes.sides;

float DraggedAlong(const Kick& kick) {
  const bool falls = kick.part == Part::kFalling, stretched = kick::IsStretchedKind(kick.chosen.kind);
  const float ball = Rise(kick.ball_speed_flat, falls || stretched ? n.ball_speed_stretched : n.ball_speed);
  const float dragged = Signed(kick.bearing - kick.ball_bearing) < 0 ? ball : -ball;
  if (falls) return dragged;
  if (stretched) return kick.swing == Swing::kLong ? dragged * n.dragged_long_stretched : dragged;
  return dragged * Of(n.dragged, kick.swing, 1);
}

float BearingSide(const Kick& kick) {
  if (kick::IsHeader(kick.part) || kick.part == Part::kOverhead || kick.part == Part::kHeel) return n.even;
  const float dragged = kick.is_shot ? 0 : DraggedAlong(kick);
  const float share = Clamped(dragged + n.even, 0, 1);
  if (!(n.aimed_from < share && share < n.aimed_to)) return share;
  if (!kick.is_users || kick.is_shot || kick.is_cross) return share;
  return share + Rise(Signed(Wrapped(kick.aimed_bearing) - kick.bearing), n.aimed_off) * n.aimed;
}

float ElevationSideOfHighBall(const Kick& kick) {
  const float gauge = kick.is_shot && !kick::IsHeader(kick.part) ? Rise(kick.gauge, n.gauge) : 0;
  const float high = Rise(kick.height, n.height);
  float share = n.high_other;
  if (kick.swing < Swing::kHeader) share = Rise(kick.ball_rising, n.falls_or_rises) * Of(n.high_more, kick.swing, 0) + Of(n.high_least, kick.swing, 0);
  const float rising = Rise(kick.ball_rising, n.rises) * Of(n.rising, kick.swing, 1);
  return Clamped(rising + (1 - (1 - share) * high * (1 - gauge)), 0, 1);
}

float ElevationSideOfLowBall(const Kick& kick) {
  switch (kick.style) {
    case Style::kGroundPass:
    case Style::kGroundPass2:
    case Style::kThroughPass:
    case Style::kLowPass: return n.even;
    case Style::kShot:
    case Style::kControlledShot:
    case Style::kKnuckleShot:
    case Style::kShot13:
    case Style::kShot14: return n.low_shot;
    default: break;
  }
  const float runs = Rise(kick.running, n.running) * n.turned_less_for_running;
  const float turned = Rise(AngleBetween(Wrapped(kick.facing), kick.bearing), {n.turned.from - runs, n.turned.to - runs});
  return n.even - turned * n.over_the_ball - Rise(kick.running_forward, n.sprint) * n.sprint_lofted * Rise(kick.elevation, n.lofted);
}

float SpeedSide(const Kick& kick) {
  if (kick::IsHeader(kick.part)) return 0;
  if (double(kick.ball_speed) * n.ball_faster > double(kick.speed))
    return Fall(kick.speed, {kick.ball_speed * n.ball_faster_least, kick.ball_speed * n.ball_faster_most}) * n.ball_faster_more + n.even;
  if (IsBackwards(kick.chosen.direction) || kick.part == Part::kHeel) return 0;
  if (!(kick.hardest * n.limit_from < kick.speed)) return n.even;  // here PES's first test keeps a NaN out
  return n.even - Rise(kick.speed, {kick.hardest * n.limit_from, kick.hardest * n.limit_to}) * n.even;
}

}  // namespace

bool AsksForHardest(const Kick& kick) {
  return !kick::IsHeader(kick.part) && !(double(kick.ball_speed) * n.ball_faster > double(kick.speed)) && !IsBackwards(kick.chosen.direction);
}

Sides SidesOf(const Kick& kick) {
  const bool is_high = !(n.ball_is_high > double(kick.height));
  return {BearingSide(kick), is_high ? ElevationSideOfHighBall(kick) : ElevationSideOfLowBall(kick), SpeedSide(kick)};
}

}  // namespace pes::kick_error
