// Is a timed thing due? (0x142121920 asks; what is timed is OPEN.) A time below nought never comes; without the switch it also needs two counts under 3.
#pragma once
#include <cstdint>

namespace pes::support_place {

struct Timed {
  float at, now;
  bool switched;
  int32_t count_a, count_b;
};
inline bool IsDue(const Timed& t) {
  if (!(t.at >= 0.0f)) return false;
  if (!t.switched && (t.count_a >= 3 || t.count_b >= 3)) return false;
  return t.now >= t.at;
}

}  // namespace pes::support_place
