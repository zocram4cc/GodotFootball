// The rule, free of PES's memory. Motions are PES's numbers.
#pragma once
#include <cstdint>

namespace pes::ran_into {

struct Doing {
  int motion;
  uint16_t frame, contact_frame;
  int next;           // OPEN: +0x47, a motion
  bool flag_3c;       // OPEN: +0x3C is not 0
  uint64_t bits;      // OPEN: the 8 bytes from +0x08
};

class Match {
 public:
  virtual Doing His() = 0;    // of the man who may have run in
  virtual Doing Theirs() = 0;
  virtual float HisSpeed() = 0;  // metres a tick
  virtual float FramesPerSecond() = 0;
  virtual bool IsATouch(int motion) = 0;  // INF: 0x140A6E340
  // 0x140A63DA0: false with `*one` set clears him.
  virtual bool Asked63DA0(bool* one) = 0;

 protected:
  ~Match() = default;
};

// 0x140A639A0
bool RanInto(Match& match);

}  // namespace pes::ran_into
