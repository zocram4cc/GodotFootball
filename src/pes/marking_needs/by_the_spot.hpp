// Two questions about a set ball: one of theirs alone by the spot (0x14052C720), the ball in or going into our area (0x140529F60).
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

struct AreaQuestions {
  virtual bool NotThisBall() = 0;  // the ball's record is not 5 at +0x1C with 3 first
  virtual void Read() = 0;
  virtual float Forward() = 0;
  virtual float ComingX() = 0;  // 0x140A57800
  virtual float ComingZ() = 0;
  virtual float BallX() = 0;
  virtual float BallZ() = 0;
  virtual float BoxLine() = 0;
  virtual float BoxHalfWidth() = 0;
};

bool BallForOurArea(AreaQuestions& q, const Numbers& n);

}  // namespace pes::marking_needs
