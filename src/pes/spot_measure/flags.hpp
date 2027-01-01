// 0x1406785F0: what is so of a spot, as bits (asked by 0x140677700). The rule; what it asks of PES's match is FlagsMatch (flags_adapter.cpp).
#pragma once
#include <cmath>
#include <cstdint>

#include "measure.hpp"

namespace pes::spot_measure {

class FlagsMatch {
 public:
  virtual float BallHeading() = 0;  // the first word of 0x140A57710
  virtual float Facing() = 0;
  virtual const Vec3& HisPlace() = 0;
  virtual float Heading() = 0;        // the caller's
  virtual float Height57450() = 0;    // +0x04 of 0x140A57450's answer, OPEN
  virtual int32_t TheirMan78() = 0;   // the other side's team, +0x78
  virtual float SpotToHisPoint(uint32_t man) = 0;  // 0x140439E50 from the spot to his point of 0x140A76240

 protected:
  ~FlagsMatch() = default;
};

// PES takes a whole turn off a difference above half a turn.
inline float ShortWay(float off) {
  if (!(std::fabs(off) <= 180.0f)) off -= (0.0f <= off ? 1.0f : -1.0f) * 360.0f;
  return off;
}

inline uint32_t SpotFlags(FlagsMatch& m, const Vec3& spot) {
  constexpr float kAt_m2 = 4.0f, kAway_m2 = 16.0f, kTurned_deg = 135.0f;
  constexpr uint32_t kAtIt = 1u << 9, kTurnedAway = 1u << 10, kUnder = 1u << 11, kTheirsTurned = 1u << 13, kAlways = 1u << 14;
  uint32_t flags = 0;
  const float ball_heading = m.BallHeading();
  const Vec3& at = m.HisPlace();
  const float dx = at.x - spot.x, dz = at.z - spot.z;
  const float squared = dz * dz + dx * dx;
  if (kAt_m2 > squared) flags = kAtIt;
  const float off = ShortWay(m.Facing() - m.Heading());
  if (!(std::fabs(off) <= kTurned_deg) && !(squared <= kAway_m2)) flags |= kTurnedAway;
  if (!(0.0f <= m.Height57450())) flags |= kUnder;
  const int32_t theirs = m.TheirMan78();
  if (uint32_t(theirs) <= 21) {
    const float turned = ShortWay(m.SpotToHisPoint(uint32_t(theirs)) - ball_heading);
    if (!(std::fabs(turned) <= kTurned_deg)) flags |= kTheirsTurned;
  }
  return flags | kAlways;
}

}  // namespace pes::spot_measure
