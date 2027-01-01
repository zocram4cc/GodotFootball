// Who of the side goes when the second-line run has been set up (0x14060F9F0): each man is asked in turn, nearest the goal first.
#pragma once

#include "numbers.hpp"
#include "spot.hpp"

namespace pes::second_line_search {

// What is asked about one man and the moment. A question is only put when the ones before it did not settle him.
class SetUpMan {
 public:
  virtual bool IsOnThePitch() = 0;
  virtual bool IsTheManTheTeamNames() = 0;  // team +0x78; OPEN whom it names
  virtual bool HasNoTaskFromTheBench() = 0;
  virtual bool OrderLetsHimRun() = 0;
  virtual bool HisRunTimerIsOver() = 0;
  virtual int RoleNumber() = 0;
  virtual bool IsHolePlayer() = 0;
  virtual bool RolesThreeAndFourStay() = 0;  // 0x140611C20, answered once for the side
  virtual Spot Place() = 0;
  virtual Spot Ball() = 0;
  virtual float Forward() = 0;  // +1 or -1: the side's way along x
  virtual float EndOfPitch() = 0;
  virtual float TheirLine() = 0;
  virtual float OurLine() = 0;
  virtual bool Past(float line, float along, float slack) = 0;  // 0x140A4C720
  virtual bool MayGoTo(const Spot& spot) = 0;                    // 0x14060CA60
};

bool GoesOnTheSetUp(SetUpMan& man, const Numbers& numbers);

}  // namespace pes::second_line_search
