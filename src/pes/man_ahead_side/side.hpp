// For a man in the middle of the pitch (0x140618E40): is the man 0x140A62850 names, ahead of him, on the ball's side of him?
#pragma once

#include "numbers.hpp"

namespace pes::man_ahead_side {

class Asks {
 public:
  virtual int Order() = 0;
  virtual int Byte288() = 0;
  virtual float MyZ() = 0;
  virtual bool ThereIsTheMan() = 0;         // 0x140A62850
  virtual float OffTheHeading_deg() = 0;    // from me to him
  virtual float HisZ() = 0;
  virtual float BallZ() = 0;
  virtual void Answer(int value) = 0;
};

void AnswerWhichSide(Asks& ask, const Numbers& numbers);

}  // namespace pes::man_ahead_side
