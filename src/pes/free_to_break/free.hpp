// Whether a man off the ball is free to break forward while the ball is on its way.
#pragma once
#include "numbers.hpp"

namespace pes::free_to_break {

template <typename He>
bool IsFreeToBreak(He& he, const Numbers& n = kPes) {
  if (!(he.HisFlag() > n.flag_above)) return false;
  if (he.SomebodyHasTheBall()) return false;
  if (!he.FindTheReceiver()) return false;  // 0x1405969B0
  he.LookAtHisSide();
  if (he.IsAPlayer() && he.Grade() > n.grade_most) return false;
  const float x = he.HisX();
  if (float(he.Direction()) * x > he.BoxLine() - n.short_of_line_m) return false;
  if (he.IsShortOf(he.TargetX(), x, n.target_behind_m)) return false;
  if (!he.IsShortOf(he.TheirNumber(), he.TargetX(), n.target_of_theirs_m)) return false;
  const float receiver_x = he.ReceiverX();
  return !he.IsShortOf(receiver_x, he.HisX(), n.receiver_m);
}

}  // namespace pes::free_to_break
