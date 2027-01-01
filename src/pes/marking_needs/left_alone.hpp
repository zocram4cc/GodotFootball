// Whether an opponent needs no marker this time (0x14052D350).
#pragma once
#include <cstdint>

#include "may_leave.hpp"

namespace pes::marking_needs {

// "He" is the opponent. Positions are metres along the pitch (x) and across (z).
struct LeftQuestions {
  virtual bool WeHaveTheBallInPlay() = 0;  // the team's byte at +0x255, the match playing
  virtual float OwnLine() = 0;             // the analysis' float of the side at +0x44
  virtual float HisX() = 0;
  virtual uint32_t BallMan() = 0;          // 0x140A627E0
  virtual uint32_t TheirChaser() = 0;      // the other team's man at +0x78
  virtual float Forward() = 0;
  virtual float BallX() = 0;
  virtual int32_t RestartKind() = 0;
  virtual uint32_t MarkerBefore(uint32_t place) = 0;
  virtual int32_t SideFirst() = 0;              // the number of the side's first man
  virtual bool IsBackManOnPitch(uint32_t number, uint32_t place) = 0;
  virtual uint8_t Closeness(uint32_t marker, uint32_t back_man) = 0;  // 0x140A62140
  virtual float Allowance() = 0;                // the settings' float at +0x14
  virtual bool AsksOfThePlace() = 0;            // 0x14052BDA0 for him and the place he would be met at
  virtual bool BallIsSlow(float seconds, bool& slow) = 0;  // time of the ball to its man; false where the distance is 0
  virtual bool AsksOfTheSide() = 0;             // 0x14052A700
  virtual float PlaceX() = 0;                   // where he would be met
  virtual bool NearLine(float line_x, float x, float margin) = 0;  // 0x140A4C720
  virtual float SettingD0() = 0;
  virtual float FacingAngle() = 0;              // his body against the other side's heading (0x140481B00)
  virtual uint32_t FirstOfSide() = 0;           // 0x140A71500, the side's entry
  virtual uint32_t FirstOfOthers() = 0;         // 0x140A71500, the others'
  virtual uint32_t SideManNamed() = 0;          // the analysis' number of the side at +0x48
  virtual float XOf(uint32_t man) = 0;
  virtual float BackLineX() = 0;                // the caller's back line, in the world
  virtual float SettingD8() = 0;
  virtual bool SettledFor(uint32_t seconds) = 0;  // 0x140A74EC0 of the ball's events is above that many seconds
  virtual bool TeamHoldsLine() = 0;             // the team's byte at +0xC12A
  virtual float Depth() = 0;                    // the team's shape at +0x7B10 (+0x8758)
  virtual float SecondDepth() = 0;              // +0x875C
  virtual float BallAcrossX() = 0;              // the analysis' ball x, asked as a line
  virtual uint32_t NearestOfOurs() = 0;         // the analysis' nearest man of the side to him
  virtual bool IsBackPlace(uint32_t place) = 0;
  // The run he is on if he does what 0x32 names: where it leads along the pitch.
  virtual bool RunsFor(uint32_t place, float& to_x) = 0;
  virtual void Asks14() = 0;                    // 0x140A63950, answer not used
  virtual float SettingB4() = 0;
  virtual float Setting110() = 0;
  virtual bool BallFarFromSpot8(float metres) = 0;  // the ball is farther than that from 0x140A6CF70's place 8
};

// True: the caller leaves him out of the list of those who need a marker.
bool LeftAlone(LeftQuestions& q, const Numbers& n, uint32_t man);

}  // namespace pes::marking_needs
