// The order of the float operations and what an unordered comparison does are PES's.
#include "rules.hpp"

#include <algorithm>
#include <cmath>

namespace pes::chance_main {

float Wrapped(float deg) {
  if (deg < 0.0f) return deg + 360.0f;
  if (deg >= 360.0f) return deg - 360.0f;
  return deg;
}

float TurnBetween(float from_deg, float to_deg) {
  const float from = Wrapped(from_deg);
  float turn = Wrapped(to_deg) - from;
  if (std::fabs(turn) > 180.0f) turn -= (turn < 0.0f ? -1.0f : 1.0f) * 360.0f;
  return std::fabs(turn);
}

Zones Window(uint8_t zone, int wing, uint8_t most) {
  uint8_t up = uint8_t(wing > 0 ? kNumbers.window_wing_side : kNumbers.window_each_way);
  uint8_t down = uint8_t(wing < 0 ? kNumbers.window_wing_side : kNumbers.window_each_way);
  up = std::min(up, most);
  down = std::min(down, most);
  const int from = zone < down ? 0 : zone - down;
  const int to = std::min<int>(uint8_t(up + zone), kNumbers.last_zone);
  return {from, to};
}

float OpponentRadius(float off_heading_deg) {
  float facing = 1.0f;
  if (!(kNumbers.facing_full_deg >= off_heading_deg))
    facing = !(off_heading_deg >= kNumbers.facing_none_deg) ? (off_heading_deg - kNumbers.facing_none_deg) / -kNumbers.facing_ramp_deg : 0.0f;
  float radius = facing * kNumbers.opponent_radius_more;
  radius += kNumbers.opponent_radius_least;
  return radius * kNumbers.opponent_radius_m;
}

bool Blocks(float dx, float dz, float to_spot_m, float radius_m) {
  float gap2 = 0.0f;
  if (radius_m <= to_spot_m || std::isunordered(radius_m, to_spot_m)) {
    gap2 = to_spot_m - radius_m;
    gap2 *= gap2;
  }
  const float away2 = dz * dz + dx * dx;
  return gap2 > away2;
}

float BallForward(float ball_forward_m, float pitch_figure_m) {
  const float from = pitch_figure_m - 25.0f, to = pitch_figure_m - 5.0f;
  if (from >= ball_forward_m) return 0.0f;
  if (ball_forward_m >= to) return 1.0f;
  return (ball_forward_m - from) / (to - from);
}

uint16_t PartnerBonus(float spot_z, float partner_z, float ball_z, float half_width_m) {
  const float off = std::fabs(spot_z - partner_z);
  if (off <= kNumbers.partner_off_m || std::isunordered(off, kNumbers.partner_off_m)) return 0;
  const float spot_from_ball = std::fabs(spot_z - ball_z), partner_from_ball = std::fabs(partner_z - ball_z);
  if (!(partner_from_ball > spot_from_ball)) return 0;
  if (!(half_width_m > std::fabs(spot_z))) return 0;
  float share = !(off >= kNumbers.partner_full_m) ? (off - kNumbers.partner_off_m) / kNumbers.partner_ramp_m : 1.0f;
  share *= kNumbers.partner_bonus;
  return uint16_t(uint8_t(int64_t(share)) + kNumbers.full_score);
}

float BearingShare(float off_best_deg) {
  if (!(0.0f < off_best_deg) && !std::isunordered(0.0f, off_best_deg)) return 1.0f;
  if (!(off_best_deg >= kNumbers.bearing_none_deg)) {
    float share = (off_best_deg - kNumbers.bearing_none_deg) / -kNumbers.bearing_none_deg;
    return share;
  }
  return 0.0f;
}

uint16_t WrongSide(uint16_t score, float ball_z, float spot_z, float within_m) {
  const float apart = std::fabs(ball_z - spot_z);
  if (!(within_m > apart)) return score;
  score = uint16_t(score - kNumbers.wrong_side_penalty);
  return int16_t(score) < kNumbers.wrong_side_most ? score : uint16_t(kNumbers.wrong_side_most);
}

uint16_t FarAcross(uint16_t score, float ball_forward_m, float pitch_figure_m, float ball_z, float spot_z) {
  if (!(std::fabs(spot_z) > kNumbers.wide_from_m)) return score;
  float deep = 0.0f;
  if (!(kNumbers.wide_deep_from_m >= ball_forward_m)) {
    deep = !(ball_forward_m >= pitch_figure_m)
               ? (ball_forward_m - kNumbers.wide_deep_from_m) / (pitch_figure_m - kNumbers.wide_deep_from_m)
               : 1.0f;
  }
  const float dz = std::fabs(ball_z - spot_z);
  float apart = 0.0f;
  if (!(kNumbers.wide_apart_from_m >= dz))
    apart = !(dz >= kNumbers.wide_apart_full_m) ? (dz - kNumbers.wide_apart_from_m) / kNumbers.wide_apart_ramp_m : 1.0f;
  deep *= kNumbers.wide_penalty;
  deep *= apart;
  float after = float(int16_t(score));
  after -= deep;
  return uint16_t(int32_t(after));
}

}  // namespace pes::chance_main
