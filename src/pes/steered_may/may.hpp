// 0x1409FA330: for event kind 27 with its value 14 or 16: yes for anybody the computer steers; for a person's man only in some of the other man's
// moves (asked by 0x1409F8A50). The rule; what it asks of PES's match is Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

namespace pes::steered_may {

class Match {
 public:
  virtual bool HumanSteers(uint32_t man) = 0;     // one of the 24 controllers has him and is not the computer's
  virtual bool Move(int which, uint32_t man) = 0;  // 0x140A6E1E0, 0x140A6E150, 0x140A6E1C0, OPEN
  virtual int OtherState() = 0;                    // the other's +0x5C, OPEN

 protected:
  ~Match() = default;
};

inline bool Allowed(Match& m, int32_t kind, int32_t value, uint32_t man, uint32_t other) {
  if (kind != 27 || (value != 14 && value != 16)) return false;
  if (man >= 22 || !m.HumanSteers(man)) return true;
  if (!m.Move(0, other) && !m.Move(1, other) && !m.Move(2, other)) return false;
  return m.OtherState() == 4;
}

}  // namespace pes::steered_may
