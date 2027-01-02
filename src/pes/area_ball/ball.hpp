// Whether a set ball is one to answer in our own area (0x1405BBD70).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::area_ball {

struct Questions {
  virtual int32_t First() = 0;  // of 0x140A3E190's record
  virtual int32_t At40() = 0;
  virtual int32_t At1C() = 0;
  virtual void Read() = 0;
  virtual float BallAcross() = 0;
  virtual float BoxHalfWidth() = 0;
  virtual float BallAlong() = 0;  // the way the man's side plays
  virtual float BoxLine() = 0;
};

bool InOurArea(Questions& q, const Numbers& n);

}  // namespace pes::area_ball
