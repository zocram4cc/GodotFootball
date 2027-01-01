// The ball out wide in their half (0x1406121E0): one attacking midfielder or hole player out on a flank goes.
#pragma once

#include "numbers.hpp"
#include "spot.hpp"

namespace pes::second_line_search {

// The moment.
class WideMoment {
 public:
  virtual bool CarriersGradeIsAboveZero() = 0;  // 0x140A50250, kind 1
  virtual Spot Ball() = 0;
  virtual float Forward() = 0;          // +1 or -1: the side's way along x
  virtual float PitchHalfWidth() = 0;
  virtual float EndOfPitch() = 0;
  virtual float InsideLane() = 0;       // pitch +0x1C, z of a line inside the touchline; OPEN which
  // A mate of this number in the team, on the pitch and answering 0x1405A4830: where 0x140596C30 has him.
  virtual bool FlaggedMate(int number, Spot& at) = 0;
};

class WideMan {
 public:
  virtual bool MayRunAtAll() = 0;              // 0x140593430, check 0x7E
  virtual bool HasPlayingStyle(int style) = 0;
  virtual bool OrderLetsHimRun() = 0;
  virtual Spot Place() = 0;
  virtual bool MayGoTo(const Spot& spot) = 0;  // 0x14060CA60
};

bool WideRunIsOn(WideMoment& moment, const Numbers& numbers);
Spot WideSpot(WideMoment& moment, const Numbers& numbers);
bool GoesWide(WideMan& man, WideMoment& moment, const Spot& wanted, const Numbers& numbers);

}  // namespace pes::second_line_search
