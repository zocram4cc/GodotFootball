// Who of a side goes for the ball (0x14050F580): the team's man for it while a bit set keeps him, else the first man fit for it, in the order of
// the analysis' ranking.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::ball_chaser {

struct Questions {
  virtual uint32_t TeamChaser() = 0;  // the team's +0x78
  virtual bool ChaserInSet(int set, uint32_t man) = 0;  // of the four the analysis keeps by his side (38129)
  virtual uint32_t Ranked(int rank) = 0;
  virtual bool OnThePitch(uint32_t man) = 0;
  virtual bool InSet(int set, uint32_t man) = 0;  // of the four at +0x253C4 by his side
  virtual bool KindZero(uint32_t man) = 0;        // the place's word at +0x4BD4
  virtual uint32_t Doing(uint32_t man) = 0;       // +0x5D0
  virtual int32_t Motion(uint32_t man) = 0;
};

// The man, or 255.
uint32_t Chaser(Questions& q, const Numbers& n, bool flag);

}  // namespace pes::ball_chaser
