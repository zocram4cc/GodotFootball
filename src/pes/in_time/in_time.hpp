// Is he there in time? `mine` and `theirs` are counts of ticks, `behind` a third one, negative when it speaks against him (INF what they are).
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::in_time {

// `ticks` turns seconds into ticks, rounded, asking PES for its rate each time.
template <typename Clock>
bool IsInTime(Clock& ticks, bool first_kind, int32_t mine, int32_t theirs, int32_t behind, bool second_kind, const Numbers& n) {
  const int32_t least = -ticks(n.most_behind_s);
  if (behind < least) behind = -ticks(n.most_behind_s);
  float spare;
  if (first_kind) {
    if (behind / n.first_parts - theirs + mine < 0) return false;
    spare = n.spare_first_s;
  } else if (second_kind) {
    const int32_t even = ticks(n.even_second_s);
    if (int32_t(std::fabs(float(behind))) < even) return true;
    if (behind / n.second_parts - theirs + mine < 0) return false;
    spare = n.spare_second_s;
  } else {
    if (behind - theirs + mine < 0) return false;
    spare = n.spare_third_s;
  }
  const int32_t needed = ticks(spare);
  return mine - theirs >= needed;
}

}  // namespace pes::in_time
