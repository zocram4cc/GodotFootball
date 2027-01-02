// Which way along x the side of an object's man plays (0x1406E7A60): +1 or -1.
#pragma once

#include "numbers.hpp"

namespace pes::side_forward {

class Asks {
 public:
  virtual int Man() = 0;                   // the part at +0xAB8, its second method
  virtual void FirstMethod() = 0;          // its first method; the answer is not used
  virtual const signed char* ForwardOfTeam(int side) = 0;  // team +0x254, nullptr without a team
};

float Forward(Asks& ask, const Numbers& numbers);

}  // namespace pes::side_forward
