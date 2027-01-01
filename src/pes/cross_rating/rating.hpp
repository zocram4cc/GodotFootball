// How good is it to play the ball into this area (0x14059A790)? 100, less for opponents in it, mates crowding the same side, a man covering it, lanes
// that are taken and a defender near its middle across.
#pragma once

#include "numbers.hpp"

namespace pes::cross_rating {

struct Place {
  float x, z;
};

struct Area {
  float x, z, long_x, wide_z;
};

class Asks {
 public:
  virtual Area Target() = 0;
  virtual Place Passer() = 0;
  virtual bool IsThePasser(int man) = 0;
  virtual bool IsTheReceiver(int man) = 0;  // 0x140A63020
  virtual Place Expected(float seconds_ahead) = 0;  // the receiver that long from now; the ball where nobody holds it
  virtual float Forward() = 0;
  // The lists by 0x140A714A0, and by 0x140A714E0 (nearest the goal first). False: the list ends here.
  virtual bool Opponent(int place, int& man) = 0;
  virtual bool Mate(int place, int& man) = 0;
  virtual bool OpponentFromGoal(int place, int& man) = 0;
  virtual Place Of(int man) = 0;
  virtual bool IsOut(int man) = 0;      // 0x140A638C0
  virtual bool IsRunning(int man) = 0;  // 0x1405A4830
  virtual bool Past(float line, float along, float slack) = 0;
  virtual bool IsTheirKeeper(int man) = 0;  // 0x140A62960
  virtual bool IsTheirNamedMan(int man) = 0;  // team +0x78
  virtual bool MarksSomebodyElse(int man, int marking_order) = 0;  // that order, and 0x140456EA0's word for him is not the passer
  virtual bool LaneToTheAreaIsTaken(float metres) = 0;  // 0x140A4F720, without the passer and the receiver
  virtual bool LaneAcrossIsTaken(float metres) = 0;     // from their line, without their keeper
  virtual float TheirLine() = 0;
};

int RateTheArea(Asks& ask, const Numbers& numbers);

}  // namespace pes::cross_rating
