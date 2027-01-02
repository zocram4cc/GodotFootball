// A pass to a man ahead and a third man running off him (0x14060FE20). First the target: of our men near the goal one the passer can reach. Then the
// third man: a hole player near the target, and the spot he runs to.
#pragma once

#include "numbers.hpp"
#include "spot.hpp"

namespace pes::second_line_search {

// A point as the analysis holds it: x, height, z, and two numbers the callees are handed along with it (OPEN what they are).
struct Point {
  float x, y, z;
  float unknown[2];
};

class Moment {
 public:
  virtual bool ThereIsAPasser() = 0;  // 0x1405969B0
  virtual float BallHeight() = 0;
  virtual Spot Ball() = 0;
  virtual float Forward() = 0;
  virtual float EndOfPitch() = 0;
  virtual bool PasserAnswersTheFlag(float seconds) = 0;  // 0x140A4E250
  virtual float Heading_deg() = 0;
  virtual float PasserFacing_deg() = 0;
  virtual float Difference_deg(float one, float other) = 0;
  virtual float PitchLine14() = 0;  // pitch +0x14, OPEN which
  virtual float PitchLine1C() = 0;  // pitch +0x1C, OPEN which
};

class TargetMan {
 public:
  virtual bool IsThePasser() = 0;
  virtual bool IsAmongThoseWhoMayRun() = 0;
  virtual bool IsHeldBack() = 0;
  virtual bool HasPlayingStyle(int style) = 0;
  virtual Spot Place() = 0;
  virtual float BearingFromBall_deg() = 0;                      // 0x140439EF0
  virtual bool Past(float line, float along, float slack) = 0;
  virtual bool BehindTheBall(float slack) = 0;
  virtual bool PasserIsClosedOff(float bearing, const Numbers& numbers) = 0;  // 0x140A4E720
  virtual bool AnOpponentCutsThePass(const Numbers& numbers) = 0;
};

class Opponent {
 public:
  virtual Spot Place() = 0;
  virtual float BearingFromBall_deg() = 0;
  virtual float Cuts(float speed) = 0;  // 0x14069CD40 for the pass from the ball to the target
};

class ThirdMan {
 public:
  virtual bool IsThePasser() = 0;
  virtual bool IsTheTarget() = 0;
  virtual bool MayRunAtAll() = 0;
  virtual bool HasPlayingStyle(int style) = 0;
  virtual bool OrderLetsHimRun() = 0;
  virtual int RoleNumberNow() = 0;
  virtual bool RoleFourStays() = 0;  // 0x140611C20
  virtual Spot Place() = 0;
  virtual Spot Target() = 0;
  virtual bool Past(float line, float along, float slack) = 0;
  virtual float ToTarget_deg() = 0;   // 0x140439FE0
  virtual float FromTarget_m2() = 0;  // 0x14044E020
};

class SpotFinder {
 public:
  virtual int Rating(const Point& point, int kind) = 0;  // 0x140A510F0 of the other side
  virtual Spot Man() = 0;
  virtual Spot Target() = 0;
  virtual bool Past(float line, float along, float slack) = 0;
  virtual float BearingFromMan_deg(const Point& point) = 0;
  virtual bool WayIsClosed(const Numbers& numbers) = 0;  // 0x140A4E720
  virtual bool MayGoTo(const Point& point) = 0;
};

bool ThirdManIsOn(Moment& moment, const Numbers& numbers);

// What the looking for a target says of one man.
enum class Target { kNo, kNoAndStopLooking, kYes };
// kYes: off is how far off the passer's facing he is, the least one wins.
Target LooksAsTarget(TargetMan& man, Moment& moment, float& off, const Numbers& numbers);
bool OpponentCuts(Opponent& opponent, const Spot& target, float bearing, Moment& moment, const Numbers& numbers);

bool MayBeTheThirdMan(ThirdMan& man, Moment& moment, const Numbers& numbers);
// True with the point's squared distance from the man where he may run to it.
bool MayRunTo(SpotFinder& finder, const Point& point, Moment& moment, float& apart_m2, const Numbers& numbers);

}  // namespace pes::second_line_search
