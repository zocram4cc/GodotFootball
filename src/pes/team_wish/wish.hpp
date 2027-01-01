// Takes over the team's word for a man (+0xB7F8) into his own state (0x14092BBB0), for a while from when it was first allowed.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::team_wish {

class Asks {
 public:
  virtual int TeamsWord() = 0;
  virtual bool IsRuledOut() = 0;       // 0x140A638C0, 0x1406EBF80 and his +0xB5AC of 3
  virtual bool SlotByteIsClear() = 0;  // one of the 24 slots names him, with byte +0xD zero
  virtual bool MayStart() = 0;         // 0x140928440
  virtual int Frame() = 0;
  virtual float FramesASecond() = 0;
  virtual int StartedAt() = 0;         // +0xC778
  virtual void SetStartedAt(int frame) = 0;
  virtual void SetHisWord(int word) = 0;  // +0xB60C
};

void TakeTheTeamsWord(Asks& ask, const Numbers& numbers);

}  // namespace pes::team_wish
