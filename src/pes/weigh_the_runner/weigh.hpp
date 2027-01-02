// How much a man counts, from a base of the caller's.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::weigh_the_runner {

template <typename He>
float WeightOfTheRunner(He& he, const Numbers& n = kPes) {
  float weight = he.Base();
  const float theirs = he.TheirNumber();
  he.Look();
  if (!he.UnknownOfTheLine(n.line_slack_m)) {  // 0x140A4C9A0
    const float away = std::abs(he.HisX() - theirs);
    float part = 0;
    if (!(n.near_m >= away)) part = !(away >= n.far_m) ? (away - n.near_m) / n.ramp_m : 1.0f;
    weight += part * n.worth;
  }
  if (he.UnknownOfHisSide(n.unknown_3) && he.UnknownOfHisPlace() == 0 && !he.UnknownException()) weight = 0;
  if (!(he.CountOfHisSide(1) > 0) && !(he.CountOfHisSide(2) > 0)) weight *= n.less;
  return weight;
}

}  // namespace pes::weigh_the_runner
