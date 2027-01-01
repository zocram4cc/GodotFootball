// Five bytes PES keeps about a man (0x140927D50); the last says he may act (the match in play, or the ball stopped and his to take).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::man_flags {

struct Questions {
  virtual void Byte0() = 0;                 // from the object at data+0x400
  virtual void Byte1() = 0;                 // data+0x3B0: 1 unless 0x140A43120 says 126
  virtual bool Byte2() = 0;                 // periods 9 and 10, data+0x310
  virtual bool InPlay() = 0;
  virtual bool InAFreeRecord() = 0;         // a record of data+0x180 names him and its +0xD is 0
  virtual uint32_t BallMan() = 0;           // 0x140A627E0
  virtual bool Asks3C950() = 0;
  virtual uint32_t StoppedFrames() = 0;     // the match's +0x11A8
  virtual uint32_t Frames(uint32_t seconds) = 0;
  virtual bool IsBallMan(uint32_t ball_man) = 0;
  virtual bool NearHisOpponentWithBall(uint32_t ball_man, float metres) = 0;  // the other side's man has it and 0x140A62690 names him
  virtual void Read() = 0;
  virtual bool IsTeamChaser() = 0;          // the team's +0x78
  virtual bool FacingAway(float degrees) = 0;
  virtual float FromBall2() = 0;
  virtual bool RecordSaysHim() = 0;         // 0x140A62EA0 of the events' record is this man
  virtual bool MotionAllows() = 0;          // 0x140A6E3F0
  virtual void Set(int byte, uint8_t value) = 0;
};

void Flag(Questions& q, const Numbers& n);

}  // namespace pes::man_flags
