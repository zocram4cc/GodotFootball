// Is he one to aim for at the far side (PES 0x14061B660; INF name)? The analysis' spot is out wide, he is not out wide on the same side,
// both attributes are high enough (INF: a tall header) and he is near enough the end line.
#pragma once

#include <cmath>

#include "numbers.hpp"

namespace pes::far_side_target {

template <class Man>
bool IsOne(Man& he) {
  he.LookUpHisSide();
  if (he.HasRole(kNumbers.role_38) && !he.IsRoleKind(kNumbers.role_kind_5)) return false;
  he.LookAtHim();
  const float his_z = he.HisZ();
  if (std::fabs(his_z) > he.BoxWidth() + kNumbers.wide_margin) {
    if ((0.f <= his_z) == !(0.f > he.SpotZ())) return false;
  }
  if (he.FieldWide() > std::fabs(he.SpotZ())) return false;
  const int first = he.Attribute(kNumbers.attribute_49);
  const int second = he.Attribute(kNumbers.attribute_29);
  if (first < kNumbers.attribute_49_from || second < kNumbers.attribute_29_from) return false;
  const float line = he.FieldDeep() - kNumbers.short_of_end;
  return !(line > he.UpTheField());
}

}  // namespace pes::far_side_target
