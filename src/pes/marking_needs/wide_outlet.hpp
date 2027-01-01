// Whether a man is the wide, high outlet of the restart just taken (0x14062C400). The marking rules leave such a man as he is.
#pragma once
#include "numbers.hpp"

namespace pes::marking_needs {

struct OutletQuestions {
  virtual bool NoSuchEvent() = 0;    // the events' record 5 is 55 first, or not 4 at +0x18
  virtual bool TakerGone() = 0;      // its player (+0x20) is no man
  virtual float TakerFromBall2() = 0;
  virtual bool TooLongAgo(float seconds) = 0;
  virtual void Read() = 0;
  virtual bool Asks62850() = 0;      // 0x140A62850 names a man
  virtual float HisOff() = 0;        // metres from the middle line, across
  virtual float BoxLine() = 0;
  virtual float BoxHalfWidth() = 0;
  virtual float HisOn() = 0;         // his x along the way his side plays
};

bool IsWideOutlet(OutletQuestions& q, const Numbers& n);

}  // namespace pes::marking_needs
