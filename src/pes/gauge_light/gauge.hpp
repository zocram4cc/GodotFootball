// A value of the man an object shows is handed on, with whether it is short of full (0x1406F8B20). OPEN what it is on screen.
#pragma once
#include "numbers.hpp"

namespace pes::gauge_light {

struct Questions {
  virtual int Shown() = 0;        // the inner object's second method; above 21: nothing shown
  virtual float Value() = 0;      // its first method's table at +0xB8, at Shown (asked again), 0 from 22 on
  virtual void Hand(float value) = 0;  // 0x141AF70F0
  virtual void Flag(bool short_of_full) = 0;  // 0x141AF2980
  virtual void Rest() = 0;        // 0x1406F8BC0
};

void Update(Questions& q, const Numbers& n);

}  // namespace pes::gauge_light
