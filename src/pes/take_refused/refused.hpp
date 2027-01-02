// Is taking the ball this way at that tick refused (0x1405912D0)? By the tick (some kinds only early, late, or on even ticks), by how far the
// ball is from where he stands and how high, and by how fast it comes.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::take_refused {

struct Asked {
  float since;     // OPEN: a count of ticks handed in; long over 3 s it refuses the later half second
  int man, tick;
  uint32_t kind;
  uint8_t airborne;  // OPEN: the seventh argument
  int level;         // OPEN: the eighth
  uint8_t pressed;   // OPEN: the ninth
};

inline int Short(uint32_t ticks) { return int16_t(uint16_t(ticks)); }
inline int Tenths(uint32_t rate, uint32_t tenths) { return Short(rate * tenths / 10u); }

// World: BallInPlayAt(tick), MatchStopped(), BallDead(), LooksAtHisClip(), Rate(), BallHeight/X/Z(), HisX/Z(), HisReachHeight(), Flag(),
// BallSpeed_kmh(tick), HisSpeed(). The place asked about is BallX/Height/Z.
template <typename World>
bool IsRefused(World& he, const Asked& a, const Numbers& n = {}) {
  he.LooksUp();
  if (!he.BallInPlayAt(a.tick + 1)) return false;
  if (he.PeriodIs(n.dead_period)) return false;
  if (he.BallStateIs(n.dead_ball_state)) return false;
  he.LooksAtHisClip();
  if (a.since > float(uint64_t(he.Rate() * n.far_seconds))) {  // every compare here takes PES's side for a value that is not a number
    if (a.tick > Short(he.Rate() >> 1)) return true;
  }
  if (a.tick > Short(he.Rate() * 2u)) return true;

  float reach;
  const uint32_t rate = he.Rate();
  if (a.kind == n.kind_56) {
    if (a.tick > Tenths(rate, 12)) return true;
    if (!(a.tick < Tenths(he.Rate(), 10)) && (a.tick & 1)) return true;
    if (a.pressed != 0 || a.airborne != a.pressed) {
      if (a.tick >= Tenths(he.Rate(), 8)) return true;
      if (a.tick < Short(he.Rate() >> 2)) return true;
      if (a.pressed != 0 && n.ground_m > he.PlaceHeight() && a.tick < Short(he.Rate() >> 1)) return true;
    }
    reach = n.reach_56;
  } else if (a.kind == n.kind_57) {
    if (a.tick < Short(rate >> 2)) return true;
    if (a.tick > Tenths(he.Rate(), 12)) return true;
    if (!(a.tick < Tenths(he.Rate(), 8)) && (a.tick & 1)) return true;
    reach = n.reach_57;
  } else {
    if (a.tick > Tenths(rate, 8)) return true;
    if (a.tick > Tenths(he.Rate(), 7) && (a.tick & 1)) return true;
    reach = n.reach_other;
    if (a.kind == n.kind_58) reach = std::fabs(he.HisX()) > std::fabs(he.PlaceX()) + n.wider_than_m ? n.reach_58_wide : n.reach_58;
  }

  const auto farther_than = [&](float m) { return std::fabs(he.HisX() - he.PlaceX()) > m || std::fabs(he.HisZ() - he.PlaceZ()) > m; };
  const bool kind_56_or_58 = a.kind == n.kind_56 || a.kind == n.kind_58;
  if (a.airborne != 0 && kind_56_or_58) {
    const float top = he.ReachHeight(n.height_asked, n.full_height_cm) + n.ground_m;
    if (he.PlaceHeight() > top) return true;
    if (a.level > 2) return true;
    if (a.level == 2) reach = n.volley_reach;
  } else if (kind_56_or_58) {
    float at_level = a.kind == n.kind_56 ? n.level_reach_56 : n.level_reach;
    bool take_r15 = true;
    if (a.level == 1) {
      if (a.tick < Tenths(he.Rate(), 4) || a.kind == n.kind_58) at_level = n.level_1_reach;
    } else if (a.level >= 4 || a.level == 3) {
      if (a.pressed != 0) return true;
      at_level = a.level == 3 ? n.level_3_reach : n.level_4_reach;
      take_r15 = false;
    }
    if (take_r15 && a.pressed != 0) at_level = n.level_any_r15;
    if (farther_than(at_level)) return true;
  } else if (a.kind == n.kind_57) {
    const float at_level = a.level >= 4 ? n.reach_57_level_4 : a.level == 3 ? n.reach_57_level_3 : n.reach_57_far;
    if (farther_than(at_level)) return true;
  }
  if (farther_than(reach)) return true;
  if (a.kind == n.kind_56 && he.PlaceHeight() > n.high_56_m) return true;
  if (he.PlaceHeight() > n.high_m) return true;

  const float speed = he.BallSpeed_kmh(a.tick);
  if (!(int32_t(he.Rate() >> 2) >= a.tick) && a.tick < int32_t(he.Rate() >> 1)) return false;
  if (n.slow_kmh > speed) {
    if (a.tick & 1) {
      const float moving = he.HisSpeed();
      if (a.kind - n.kind_56 > 1u) return true;
      if (!(moving > n.moving_over)) {
        if (n.low_m > he.PlaceHeight()) return true;
        if (a.airborne != 0 || a.pressed != 0) return true;
      }
      if (a.level == 1) return true;
    }
    if (a.kind == n.kind_56) return false;
    if (a.tick <= Short((he.Rate() * 3u) >> 2)) return false;
    return a.tick % 4 != 0;
  }
  if (!(n.fast_kmh > speed)) return false;
  bool watch_near = he.PlaceHeight() > n.head_high_m;
  if (!watch_near) watch_near = a.tick < Tenths(he.Rate(), 3) || a.tick > Short(he.Rate());
  if (watch_near && farther_than(n.near_m) && (a.tick & 1)) return true;
  if (n.medium_kmh <= speed) return false;
  const bool among = a.kind == n.kind_57 || a.kind == n.kind_58 || a.kind == n.kind_59 + 1;
  if (!among && a.pressed == 0) {
    if (a.kind != n.kind_56) return false;
    if (a.tick <= Short(he.Rate() >> 1)) return false;
    return (a.tick & 1) != 0;
  }
  if (he.Flag() == 0 && a.tick <= Short(he.Rate() >> 1)) return false;
  return (a.tick & 1) != 0;
}

}  // namespace pes::take_refused
