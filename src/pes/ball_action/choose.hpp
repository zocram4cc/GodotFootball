// Which action a computer man takes: the tries in their order, the first that says yes wins (0x142113390).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::ball_action {

// Each try writes what it found where PES's does; `first` is the number the tries leave (above 0 ends the search).
struct Tries {
  int32_t* action;
  virtual bool InARecord() = 0;        // one of the 24 records of data+0x180 names him
  virtual bool Try587EC0() = 0;        // action 73
  virtual bool Try58BCF0(bool in_record) = 0;  // action 67
  virtual int32_t First() = 0;
  virtual bool HisMotionIs62() = 0;    // the man's +0x5D0
  virtual bool Try585020(bool from_tail) = 0;  // action 21
  virtual bool OtherBodyIs4() = 0;
  virtual bool Try58F600() = 0;        // action 71
  virtual bool Refused58F430() = 0;
  virtual bool ByteOf6th() = 0;
  virtual bool Try58C870(bool& second) = 0;  // action 74 or 70
  virtual float BallHeight() = 0;
  virtual bool Try58E680() = 0;        // action 68
  virtual bool Try5879E0() = 0;        // action 74, the other way
  virtual bool ByteOf4th() = 0;
  virtual bool Try5863D0() = 0;        // action 76
  virtual bool Try588B60() = 0;        // action 72
  virtual bool MotionIsTurning() = 0;  // his motion is 8 or 11
  virtual uint16_t MotionLeft() = 0;
  virtual bool OtherMotionCounts(uint16_t& left) = 0;  // 0x140A6E150 or 0x140A6E5E0 of the other's motion; how much of it is left
  virtual void Wrote(Action action) = 0;  // the bytes each action leaves in the caller's record
  virtual void Wrote74Other() = 0;
  virtual void WroteTurn() = 0;
};

void Choose(Tries& t, const Numbers& n);

}  // namespace pes::ball_action
