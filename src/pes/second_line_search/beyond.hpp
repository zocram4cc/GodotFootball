// With the ball low and short of the goal line (0x140611140): a man with room beside him runs beyond the man on the ball.
#pragma once

#include "numbers.hpp"
#include "spot.hpp"

namespace pes::second_line_search {

class BeyondMoment {
 public:
  virtual bool ThereIsAManOnTheBall() = 0;  // 0x140A627E0
  virtual float BallHeight() = 0;
  virtual float BallX() = 0;
  virtual float Forward() = 0;
  virtual float EndOfPitch() = 0;
  // Of the man on the ball: where he faces, where 0x1404AB8E0 points for him, and the side's heading, in degrees.
  virtual void ReadDirections() = 0;
  virtual float CarrierFacing_deg() = 0;
  virtual float CarrierPointing_deg() = 0;
  virtual float Heading_deg() = 0;
  virtual float Difference_deg(float one, float other) = 0;  // 0x14043A0A0
};

class BeyondMan {
 public:
  virtual bool MayRunAtAll() = 0;
  virtual bool IsAmongThoseWhoMayRun() = 0;
  virtual bool OrderLetsHimRun() = 0;
  virtual int RoleNumberNow() = 0;
  virtual bool RolesThreeAndFourStay() = 0;
  virtual bool IsHeldBack() = 0;
  virtual bool HasPlayingStyle(int style) = 0;
  virtual float X() = 0;
  virtual bool Past(float line, float along, float slack) = 0;
  virtual bool BehindTheBall(float slack) = 0;
  virtual float FromCarrier_m2() = 0;    // 0x14044E020
  virtual float FromCarrier_deg() = 0;   // 0x140439FE0
  virtual bool HasAMateBeside(const Numbers& numbers) = 0;  // MateIsBeside for any mate
};

// What is asked about a mate, to tell whether he has the place already.
class BeyondMate {
 public:
  virtual bool AnswersTheFlag() = 0;             // 0x1405A4830
  virtual bool BehindTheBall(float slack) = 0;
  virtual Spot Place() = 0;
};

bool RunBeyondIsOn(BeyondMoment& moment, const Numbers& numbers);
bool MayRunBeyond(BeyondMan& man, BeyondMoment& moment, const Numbers& numbers);
bool MateIsBeside(BeyondMate& mate, const Spot& man, const Numbers& numbers);

}  // namespace pes::second_line_search
