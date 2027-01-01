// Whether an opponent stands among the side's set men at a restart of kind 5 (0x14052A350).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::marking_needs {

struct SetMenQuestions {
  virtual bool NotThisRestart() = 0;  // in play, another kind than 5, the side has the ball, +0xB8B0 is not 1, or 0x140A63880 says so
  virtual void ReadHim() = 0;
  virtual float SecondDepth() = 0;
  virtual float HisOn() = 0;  // his x, along the way the side plays
  virtual float HisZ() = 0;
  virtual bool IsSetMan(uint32_t place) = 0;  // on the pitch and in the team's bit set +0x890C
  virtual float PlaceZ(uint32_t place) = 0;
};

bool AmongTheSetMen(SetMenQuestions& q, const Numbers& n, bool marked_before);

}  // namespace pes::marking_needs
