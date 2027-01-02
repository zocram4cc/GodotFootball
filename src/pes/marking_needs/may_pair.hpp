// Whether a man may be paired with an opponent at all (0x140527E10).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::marking_needs {

struct PairQuestions {
  virtual void AskedAndNotUsed() = 0;  // outside restarts, neither lone nor urgent: settings, frame rate, him
  virtual bool Unfit() = 0;            // 0x140A3C9B0
  virtual bool Does6D() = 0;
  virtual int32_t Kind() = 0;          // of the man's place: 0 the keeper, 1 INF a defender
  virtual bool HeIsWideOutlet() = 0;   // wide_outlet.hpp
  virtual bool Asks11() = 0;           // 0x140A63950 with 11
  virtual bool StaysUp() = 0;
  virtual bool HeIsNamed() = 0;        // +0xB8D0
  virtual float HisZ() = 0;
  virtual float PlaceZ() = 0;
  virtual float BoxHalfWidth() = 0;
  virtual float HisX() = 0;
  virtual float BallX() = 0;
  virtual bool Threat() = 0;
};

bool MayPair(PairQuestions& q, const Numbers& n, bool lone, bool urgent, int32_t restart);

}  // namespace pes::marking_needs
