// The first frame at which a man can take the ball that is going out past the goal line (0x14058EC10).
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::past_line_ball {

// What 0x1406B4580 says of one frame.
struct Try {
  bool taken;
  int kind, later_frame;
  float value_4c;
  uint16_t word_18;
};

class Asks {
 public:
  virtual bool MayAsk() = 0;           // the caller's flag and the latest event's side
  virtual float OtherSideNear() = 0;   // 0x140A4DCC0
  virtual void Prepare() = 0;          // 0x1406B3C50, 0x140581B70 and the man's place
  virtual int FirstFrame() = 0;        // 0x1405082A0
  virtual int EndFrame() = 0;          // 0x140508280
  virtual void ReadBall(int frame, float& x, float& z) = 0;  // 0x140A6CF70
  virtual float PitchEnd() = 0;
  virtual float PitchZ1C() = 0;
  virtual float PitchFirst() = 0;
  virtual Try TryAt(int frame, int action) = 0;
};

struct Answer {
  bool found = false;
  bool writes_frame = false;
  int frame = -1;
  uint16_t word = 0;
};

Answer FirstFrameHeCanTake(Asks& ask, const Numbers& numbers);

}  // namespace pes::past_line_ball
