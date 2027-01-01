// The weight of an opponent standing inside a wide ball (0x140529490): the more of it the more he needs a man.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::marking_needs {

struct InsideQuestions {
  virtual float Already() = 0;  // 0x1405296B0, the weight is never less than this
  virtual bool Asks62180() = 0;  // 0x140A62180 of the other side with 5
  virtual void Him(float& x, float& z) = 0;
  virtual void Ball(float& x, float& z) = 0;
  virtual void AsksOtherTeam() = 0;  // 0x140A48A30, not used
};

float InsideBallWeight(InsideQuestions& q, const Numbers& n);

}  // namespace pes::marking_needs
