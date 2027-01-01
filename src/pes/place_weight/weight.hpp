// How much a place is worth, 0 to 1: how far along it is, how wide (weighted by the settings), and the ball's own part (0x14062EDC0).
#pragma once
#include "numbers.hpp"

namespace pes::place_weight {

struct Questions {
  virtual float Forward() = 0;
  virtual float X() = 0;
  virtual float Z() = 0;
  virtual float BoxLine() = 0;
  virtual float BoxHalfWidth() = 0;
  virtual float WidthShare() = 0;  // the settings' float at +0x20
  virtual float BallPart() = 0;    // 0x140A72FB0
};

float Worth(Questions& q, const Numbers& n);

}  // namespace pes::place_weight
