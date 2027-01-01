// Whether an opponent is left out of those who need a marker before any place is looked at (0x140528070).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::marking_needs {

struct OutQuestions {
  virtual bool IsTheirMan40FD0() = 0;        // he is the one 0x140A40FD0 names of our team
  virtual bool HasMarkerAlready() = 0;       // the marking's marked_by of his place is a man
  virtual bool OffThePitch() = 0;
  virtual bool InPlay() = 0;
  virtual bool TakesOrStandsAtRestart() = 0;  // the ball's man, the analysis' +0x2483C, the taker or the second
  virtual bool MotionStillRunning(float seconds) = 0;  // motion 17 or 80, 82, 87 with more than that left
  virtual void AheadOfHim() = 0;             // where he is 0.42 s on
  virtual bool IsKeeper() = 0;               // his place's kind is 0
  virtual uint8_t Asks53F90() = 0;           // 0x140A53F90; OPEN
  virtual bool Motion65() = 0;
  virtual bool FarPastOurLineOrBall(float metres) = 0;
};

bool LeftOut(OutQuestions& q, const Numbers& n);

}  // namespace pes::marking_needs
