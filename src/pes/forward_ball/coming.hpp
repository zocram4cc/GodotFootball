// Is a ball on its way forward through the middle (0x1405A4B90)? The man asked about is whoever has the ball, else the one it is expected at,
// else the side's man of note. While the other team's state is 3 or 4: a ball played within two seconds, from at least 7 m off, aimed on the
// side's forward half and within 50 degrees of straight forward. Otherwise: his partner, 7 m from the ball, in the same cone.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::forward_ball {

// World: see pes_adapter.cpp.
template <typename World>
bool IsComingForward(World& he, const Numbers& n = {}) {
  int man = he.HolderOrExpected();
  if (static_cast<unsigned>(man) > 21) {
    man = he.ManOfNote();
    if (static_cast<unsigned>(man) > 21) return false;
  }
  const uint32_t state = he.LooksUpTheSides();
  if (state - n.their_state_least <= 1u) {
    if (std::fabs(he.AimZ()) > he.BoxLine() - n.inside_box_line_m) return false;
    if (0.0f > he.Forward() * he.AimX()) return false;
    if (!he.FindsTheKick(man, n)) return false;
    if (he.TicksSinceTheKick() > int32_t(he.TicksPerSecondWhole() * n.recent_rates)) return false;
    const auto from = he.KickedFrom();
    const float x = he.AimX() - from.x, z = he.AimZ() - from.z;
    if (n.at_least_m2 > z * z + x * x) return false;
    return !(he.TurnedFromForward(he.WayFromTheKickToTheAim()) > n.within_deg);
  }
  if (he.ClipMotion(man) != n.clip_motion) return false;
  const uint32_t partner = he.Partner(man);
  if (partner > 21) return false;
  he.LooksAtThePartner(partner);
  if (he.AsksAboutHisPlace(state) != n.answer_3) return false;
  if (std::fabs(he.PartnerZ()) > he.BoxLine() - n.inside_box_line_m) return false;
  if (0.0f > he.Forward() * he.PartnerX()) return false;
  if (n.at_least_m2 > he.SquaredFromTheBall()) return false;
  return !(he.TurnedFromForward(he.WayFromTheBallToHim()) > n.within_deg);
}

}  // namespace pes::forward_ball
