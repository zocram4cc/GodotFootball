// 0x14052A190: is this man one of those his side has named for it (asked by 0x14052F720 and 0x140532F70). The rule; what it asks of PES's match is Match.
#pragma once
#include <cstdint>

namespace pes::named_men {

class Match {
 public:
  virtual bool StoppedPlayKind() = 0;   // the match's +0x116C is 1, OPEN
  virtual bool Holds63880() = 0;        // 0x140A63880, OPEN
  virtual bool Holds533A0() = 0;        // 0x140A533A0(0), OPEN
  virtual bool Holds510C10() = 0;       // 0x140510C10, OPEN
  virtual bool EventAllows() = 0;       // the ball's last event: +0x1C is 4 and its kind 3
  virtual bool BallInPlace() = 0;       // bit 10 of 0x140A72E70's answer for the ball, seen along the side's attack
  virtual int32_t Named(int which) = 0;  // the team's +0x4B14 and +0x4B18
  virtual bool SecondCounts() = 0;      // the team's +0xB8B0
  virtual bool Chosen41CC0() = 0;       // 0x140A41CC0 of the team's +0xC48, OPEN
  virtual uint32_t Mask() = 0;          // the team's +0x890C: a bit by number

 protected:
  ~Match() = default;
};

inline bool IsNamed(Match& m, uint32_t man) {
  const auto bit = [&] { return (int32_t(m.Mask()) >> ((man < 22 ? man % 11 : 0) & 31) & 1) != 0; };
  if (m.StoppedPlayKind()) {
    if (!m.EventAllows() || !m.BallInPlace()) return false;
  } else {
    if (m.Holds63880()) return false;
    if (!m.Holds533A0()) return m.Holds510C10() && bit();
  }
  if (m.Named(0) == int32_t(man)) return true;
  if (!m.SecondCounts()) return false;
  if (m.Named(1) == int32_t(man)) return true;
  if (m.Chosen41CC0()) return true;
  return bit();
}

}  // namespace pes::named_men
