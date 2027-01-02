// Whether a point is taken for a man to run to (0x14065FF20, asked by the run into space, 0x140664EE0).
#pragma once
#include "numbers.hpp"

namespace pes::run_point {

struct Questions {
  virtual bool Zoned() = 0;            // 0x140A4F1E0 of where he is
  virtual float DistanceSquared() = 0;  // the caller's, to the point
  virtual int Asks62180() = 0;
  virtual bool Asks5A4830() = 0;
  virtual float TurnedFrom() = 0;      // degrees between the team's heading and the caller's
  virtual float HisZ() = 0;
  virtual float PointZ() = 0;
  virtual float BallZ() = 0;
  virtual float BoxHalfWidth() = 0;
  virtual float OffThePoint() = 0;     // degrees between the team's heading and the way to the point
  virtual float TurnedBack() = 0;      // TurnedFrom with the headings the other way round
  virtual bool PastTheBall(float margin_m) = 0;  // 0x140A4C720 of the ball's x and his
  virtual float PlaceZ() = 0;
};

bool Taken(Questions& q, const Numbers& n);

}  // namespace pes::run_point
