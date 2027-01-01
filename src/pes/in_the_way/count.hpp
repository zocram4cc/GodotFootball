// 0x1405975C0: how many of a side stand so that 0x1405A4830 says yes (asked by 0x1405AA480). The rule; what it asks of PES's match is Match.
#pragma once
#include <cstdint>

namespace pes::in_the_way {

struct Numbers {
  float aside_margin_m = 1.0f;   // handed to 0x140A4C9A0
  uint32_t most_seconds = 4;     // between the two ticks of his record
};

inline constexpr Numbers kStock{};

class Match {
 public:
  virtual bool OnPitch(uint32_t man) = 0;
  virtual bool InTheWay(uint32_t man) = 0;                // 0x1405A4830(man, 0, the caller's flag)
  virtual bool MovedAside(uint32_t man, float margin) = 0;  // 0x140A4C9A0
  virtual void TicksOf(uint32_t number, uint32_t& from, uint32_t& to) = 0;  // 0x140A401C0 of the side's +0xA2CC, +4 and +8
  virtual uint32_t SecondOfTicks() = 0;                   // 0x141E532E0

 protected:
  ~Match() = default;
};

// `strict` leaves out whoever is moved aside or whose record spans too long.
inline uint8_t CountInTheWay(Match& m, const Numbers& n, int32_t side, bool strict) {
  uint8_t count = 0;
  for (uint32_t k = 0; k < 11; ++k) {
    const uint32_t man = uint32_t(side) * 11 + k;
    if (man >= 22 || !m.OnPitch(man) || !m.InTheWay(man)) continue;
    if (strict) {
      if (m.MovedAside(man, n.aside_margin_m)) continue;
      uint32_t from = 0, to = 0;
      m.TicksOf(k, from, to);
      const uint32_t longest = m.SecondOfTicks() * n.most_seconds;
      if (to - from > longest) continue;
    }
    ++count;
  }
  return count;
}

}  // namespace pes::in_the_way
