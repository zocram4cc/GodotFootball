// 0x1405A5EB0: is the man about as far up as the other side's line, or up with a ball near him (asked by 0x140592FD0). The rule; what it asks of PES's
// match is Match (pes_adapter.cpp).
#pragma once
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"

namespace pes::by_their_line {

using carrier::Vec3;

struct Numbers {
  float past_outside_m = -10.0f;  // against the line, where 0x140A4F1E0 of his place answers 0
  float ball_past_m = -12.0f, man_past_m = -7.0f, level_with_ball_m = 14.0f;
};

inline constexpr Numbers kStock{};

class Match {
 public:
  virtual int AreaOfHim() = 0;        // 0x140A4F1E0 of his place
  virtual float TheirLine() = 0;      // the analysis's +0x44 of the other side, 20 bytes a side; OPEN
  virtual const Vec3& Place() = 0;
  virtual const Vec3& Ball() = 0;
  virtual bool Past(float a, float b, float slack) = 0;  // 0x140A4C720 along his side's attack

 protected:
  ~Match() = default;
};

inline bool UpWithTheirLine(Match& m, const Numbers& n) {
  const int area = m.AreaOfHim();
  const float line = m.TheirLine();
  if (area == 0 && m.Past(line, m.Place().x, n.past_outside_m)) return true;
  if (!m.Past(line, m.Ball().x, n.ball_past_m) || !m.Past(line, m.Place().x, n.man_past_m)) return false;
  return n.level_with_ball_m > std::fabs(m.Ball().z - m.Place().z);
}

}  // namespace pes::by_their_line
