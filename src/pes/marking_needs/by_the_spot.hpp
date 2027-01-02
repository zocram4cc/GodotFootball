// A question about a set ball: one of theirs alone by the spot (0x14052C720).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::marking_needs {

struct AloneQuestions {
  virtual bool NotThisRestart() = 0;             // in play, not kind 4, or the man is none
  virtual uint32_t Nearest(int rank) = 0;        // the other side's men from the spot
  virtual float MetresFromSpot(uint32_t man) = 0;
};

// Whether just one of them, not `man`, is by the spot. `given` is a man (0 to 21) or none.
bool OneAloneByTheSpot(AloneQuestions& q, const Numbers& n, uint32_t man, uint32_t given);

}  // namespace pes::marking_needs
