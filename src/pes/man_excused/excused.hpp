// Is the man excused (0x140528070)? Yes for most who are somebody in particular just now; else by where he will be 0.42 s from now.
#pragma once

#include "numbers.hpp"

namespace pes::man_excused {

class Asks {
 public:
  virtual bool IsTheTeamsMan() = 0;       // 0x140A40FD0
  virtual int CallersWord() = 0;          // the caller +0x84 + 4 * number
  virtual bool IsOnThePitch() = 0;        // and a player's number at all
  virtual int MatchValue() = 0;
  virtual bool IsSomebodyNow() = 0;       // on the ball, the analysis' man, the match's +0x173C or +0x1740
  virtual int Action() = 0;
  virtual int Frames1A() = 0;
  virtual int Frames22() = 0;
  virtual float FramesASecond() = 0;
  virtual float XAhead(float step, int table, float seconds) = 0;
  virtual int RoleOfTheirSameNumber() = 0;
  virtual int AnswerOf53F90() = 0;        // 0x140A53F90
  virtual float Forward() = 0;
  virtual float TheirLine() = 0;
  virtual float BallX() = 0;
};

bool IsExcused(Asks& ask, const Numbers& numbers);

}  // namespace pes::man_excused
