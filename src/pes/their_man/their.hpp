// The other side's man for this one (0x14062AC40): who of theirs has the ball, else the man their team names.
#pragma once

#include "numbers.hpp"

namespace pes::their_man {

class Asks {
 public:
  virtual int ManOnTheBall() = 0;            // 0x140A627E0
  virtual int NamedManOfTeam(int side) = 0;  // team +0x78
};

int TheirMan(Asks& ask, int man, const Numbers& numbers);

}  // namespace pes::their_man
