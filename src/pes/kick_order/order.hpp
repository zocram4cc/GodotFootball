// The order for a man to play the ball to a place (0x1405B8000): the place is the one asked for, unless it is in the region of bit 11, where
// 0x14050D250 gives it.
#pragma once
#include "numbers.hpp"

namespace pes::kick_order {

struct Questions {
  virtual unsigned Region() = 0;                 // 0x140A72E70 of the place asked for, the way the man's side plays
  virtual void AimInRegion(int kind) = 0;        // 0x14050D250
  virtual void AimAsAsked() = 0;
  virtual void Send(int kind) = 0;               // builds the record and hands it to 0x14050EE40
};

void Order(Questions& q, const Numbers& n);

}  // namespace pes::kick_order
