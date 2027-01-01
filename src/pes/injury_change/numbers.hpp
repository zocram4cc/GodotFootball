// The numbers of the change for a hurt man. Values are PES's own, as the program holds them.
#pragma once

namespace pes::injury_change {

struct Numbers {
  int bad_enough = 1;  // the level of his injury (INF) has to be above this
  int why = 2;         // the reason handed on with the change (INF: injury)
};

}  // namespace pes::injury_change
