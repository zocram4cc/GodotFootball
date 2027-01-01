// A mate with order 30 who is going to about the same place across the pitch (0x1405AB180).
#pragma once

#include "numbers.hpp"

namespace pes::mate_across {

class Asks {
 public:
  virtual bool IsAMate(int number) = 0;    // on the pitch, and not the man himself
  virtual int Order(int number) = 0;
  virtual float Ranked(int number) = 0;    // team +0xC064 by the byte +0xC112, OPEN which
  virtual float TargetZ(int number) = 0;   // 0x140596C30
  virtual float SpotZ() = 0;
};

// The mate's number in the team, or -1.
int MateGoingThere(Asks& ask, float asked_with, const Numbers& numbers);

}  // namespace pes::mate_across
