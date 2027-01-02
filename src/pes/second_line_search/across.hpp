// A man of ours has just played the ball across (0x140610A30): one man on the far side comes in.
#pragma once

#include "numbers.hpp"
#include "spot.hpp"

namespace pes::second_line_search {

// The kick and the moment.
class AcrossMoment {
 public:
  virtual bool OurManHasKicked() = 0;        // the latest event (0x140A3E190) is a kick, by a man of the side
  virtual int FramesSinceTheKick() = 0;
  virtual float FramesASecond() = 0;         // 0x141E532D0
  virtual Spot PlayedTo() = 0;               // 0x140A6CBD0 of the event
  virtual Spot Ball() = 0;
  virtual float Heading_deg() = 0;           // team +0x250
  virtual float BearingOf_rad(float x, float z) = 0;  // 0x140A92D40
  virtual float Difference_deg(float one, float other) = 0;  // 0x14043A0A0
};

class AcrossMan {
 public:
  virtual bool IsTheKicker() = 0;
  virtual bool MayRunAtAll() = 0;            // 0x140593430, check 0x7E
  virtual bool IsAmongThoseWhoMayRun() = 0;  // team +0xB8B8
  virtual bool OrderLetsHimRun() = 0;
  virtual int RoleNumberNow() = 0;
  virtual bool RolesThreeAndFourStay() = 0;  // 0x140611C20
  virtual bool IsHeldBack() = 0;             // 0x140611BD0
  virtual bool HasPlayingStyle(int style) = 0;
  virtual Spot Place() = 0;
  virtual float Forward() = 0;
  virtual float EndOfPitch() = 0;
  virtual bool Past(float line, float along, float slack) = 0;  // 0x140A4C720
  virtual bool BehindTheBall(float slack) = 0;                  // 0x140A4C9A0
  virtual float TowardGoal_deg() = 0;                           // 0x140439F90
  virtual int Rank() = 0;                                       // the analysis' rank of him, 0 nearest the goal
  virtual float OwnLine() = 0;                                  // the analysis +0x38 of the side
  virtual bool TakesTheRun() = 0;                               // 0x14060D4D0: also writes the spot
};

bool IsPlayedAcross(AcrossMoment& moment, const Numbers& numbers);
bool ComesInFromTheFarSide(AcrossMan& man, AcrossMoment& moment, const Numbers& numbers);

}  // namespace pes::second_line_search
