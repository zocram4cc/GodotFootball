// 0x1405B5A00: does this man go for the ball (asked by 0x1405B6490): first past the other side's keeper, then against his own side and theirs in the
// rankings. The rule; what it asks of PES's match is Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::go_for_ball {

using carrier::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeam = 11;

struct Event {
  int32_t kind;
  uint32_t at_tick;  // +0x10
};

// What the keeper is doing: the move and how long it still has (its +0x22 less +0x1A).
struct Move {
  int move;
  int16_t ticks_left;
};

class Match {
 public:
  virtual uint32_t Tick() = 0;
  virtual bool InPlayKind() = 0;                 // the match's +0x116C is 1, OPEN
  virtual Event LastEvent() = 0;                 // 0x140A3E190(0)
  virtual uint32_t ManOfEvent() = 0;             // 0x140A62EA0 of the event's +4
  virtual uint32_t BallHolder() = 0;
  virtual uint32_t Keeper(int side) = 0;         // 0x140A62690
  virtual Move DoingOf(uint32_t man) = 0;        // 0x140A48910
  virtual void ReadRecord(uint32_t man) = 0;     // 0x140A489F0, the answer unused
  virtual void Motions(uint32_t keeper) = 0;     // reads the keeper's
  virtual Vec3 KeeperPlace() = 0;
  virtual Vec3 MyPlace() = 0;
  virtual Vec3 BallNow() = 0;                    // 0x140A57800
  virtual float BallOffKeeper(const Vec3& ball, const Vec3& keeper) = 0;  // 0x140439E50, 0x140A57710, 0x1404583B0
  // One look `tick` ticks on: do the ball's way and the keeper's or the man's cross, by 0x140A907C0 or 0x140A90D80?
  virtual bool LookCrosses(int16_t tick, const Vec3& keeper, const Vec3& me, const Vec3& ball, float margin, bool& stop) = 0;
  virtual float Atan2(float x, float z) = 0;
  virtual float AngleBetween(float a, float b) = 0;
  virtual void Note64680() = 0;                  // 0x140A64680 with a constant of the program
  virtual uint32_t SecondOfTicks() = 0;
  virtual uint32_t SideMan78() = 0;              // his team's +0x78, read at the start
  virtual float BallHeight() = 0;                // 0x140A57800 again
  virtual float BallObjectHeight() = 0;          // the ball's own +0x04
  virtual float Reach(uint32_t man) = 0;         // 0x14044E0D0
  virtual int32_t RankedMan(int side, uint32_t nth) = 0;      // the analysis's ranking at +0x24840
  virtual bool OnPitch(uint32_t man) = 0;
  virtual bool Masked(int side, int which, uint32_t man) = 0;  // analysis +0x253C4, three masks a side of four words
  virtual int32_t OtherRankedMan(int side) = 0;
  virtual float OtherRankedSquared(int side) = 0;
  virtual float OtherSecondSquared(int side) = 0;
  virtual float RankedSquaredFrom(uint32_t man) = 0;          // 0x14044E020
  virtual bool MovingNot62(uint32_t man) = 0;                 // his motion's +0x5D0 is not 62
  virtual float TurnedFromPoint() = 0;                        // 0x140458740, 0x140439E50, 0x140481B00: his way against his record's point +0x1414
  virtual int RecordNote20(uint32_t man) = 0;
  virtual float NearestOfOtherList(bool second_side) = 0;     // analysis +0x24710: entry 0 or 11, squared
  virtual float RankedOwnSquared(uint32_t man) = 0;
  virtual bool BallFlag80() = 0;                              // the ball's +0x80 is 1, OPEN

 protected:
  ~Match() = default;
};

bool GoesForTheBall(Match& m, const Numbers& n, uint32_t man);

}  // namespace pes::go_for_ball
