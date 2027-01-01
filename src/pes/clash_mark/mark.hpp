// The mark of one man's action against another's (0x1405B6D40).
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::clash_mark {

class Asks {
 public:
  virtual int HisAction() = 0;
  virtual int MyAction() = 0;
  virtual uint32_t HisBits() = 0;   // record +8
  virtual uint32_t MyBits() = 0;
  virtual int His3C() = 0;
  virtual int His44() = 0;
  virtual void AskBeforeTheHold() = 0;  // 0x1405B6870 then 0x140A72E70: the answers are not used
  virtual bool PadAnswers() = 0;        // 0x140A58830 of his pad
  virtual bool IsHeld() = 0;            // 0x1405B7390
  virtual bool IsMyEvent6Or7() = 0;     // the latest event
  virtual float HisTurnFromBall_deg() = 0;  // 0x1404583B0 of his record +0x124 and 0x140A57710
  virtual float HisTurnFromMe_deg() = 0;    // ... and my body +0x554
  virtual float HisPlaceToBall_m() = 0;     // record +0x64 against 0x140A57800
};

uint8_t Mark(Asks& ask, const Numbers& numbers);

}  // namespace pes::clash_mark
