// The picture of the match that 0x140A7BEE0 takes: the ball, and of every player on the pitch where he is, how he moves and faces, and his order.
#pragma once

#include "numbers.hpp"

namespace pes::match_snapshot {

class Asks {
 public:
  virtual void TakeTheBall() = 0;
  virtual bool TeamStartsFlagged(int team) = 0;  // the team's byte +0x140
  virtual bool IsOnThePitch(int man) = 0;
  virtual void TakeAbsent(int man) = 0;
  virtual void TakeMan(int team, int number) = 0;
  virtual int Action(int man) = 0;
  virtual void SetTheTeamsFlag(int team) = 0;
};

void Take(Asks& ask, const Numbers& numbers);

}  // namespace pes::match_snapshot
