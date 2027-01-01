// 0x140581D40: the man and the ball at one tick - can he play it then, and how. The rule; what it asks of PES's match is Match (pes_adapter.cpp). It
// fills the touch record and the answers its caller (0x14058BD90) keeps for the best tick so far.
#pragma once
#include <cstdint>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::ball_meeting {

using carrier::Vec3;

// The record of the touch handed to 0x1406B4580; only what is written here.
struct Touch {
  uint8_t unknown_00[0x44];
  Vec3 ball, target, velocity;  // +0x44, +0x50, +0x5C
  float heading;                // +0x68, 0 to 360
  uint16_t since, tick;         // +0x6C (the caller's start tick), +0x6E
  uint8_t how, forced;          // +0x70, +0x71
  uint8_t unknown_72[7], flag_79;
};

// What 0x1406B4580 answers with.
struct Found {
  int32_t kind, in_ticks;  // +0, +4
  uint8_t unknown_08[0x10];
  uint16_t way[3];         // +0x18
  uint8_t unknown_1E[0x1E];
  uint16_t motion_id;      // +0x3C
  uint8_t unknown_3E[0x16];
  uint8_t marked;          // +0x54
};

struct Asked {
  uint32_t man, tick, start_tick;  // the tick looked at, and the first of the caller's search
  const Vec3& target;
  const float& facing;  // degrees
  const uint8_t& how;   // 0: none asked for
  uint8_t no_target;    // argument 14
  uint8_t flags;        // 1: no last look, 2: no look of `how`, 4: no first look, 8: into the record
};

struct Answer {
  uint8_t& touched;        // the first argument
  uint8_t &now, &forced_now;  // arguments 2 and 3
  int32_t &at_tick, &after;   // arguments 6 and 7
  uint8_t& later;             // argument 8
  uint16_t* way;              // argument 9
};

class Match {
 public:
  virtual const Vec3& BallAt(uint32_t tick) = 0;      // 0x140A6CF70
  virtual float BallSpeedAt(uint32_t tick) = 0;       // 0x140A57650, metres a tick
  virtual float TicksPerSecond() = 0;                 // 0x141E532D0
  virtual uint32_t SecondOfTicks() = 0;               // 0x141E532E0
  virtual const Vec3& Place(uint32_t man) = 0;        // of the motion read at the start
  virtual const Vec3& Velocity(uint32_t man) = 0;
  virtual float Kmh() = 0;                            // 0x140477130 of that motion
  virtual float ToKmh(float metres_a_tick) = 0;       // 0x14042D470
  virtual float Line4C8DC0(float value) = 0;          // 0x1404C8DC0
  virtual int TeamValue6A4(int side, uint32_t number) = 0;  // OPEN
  virtual float OtherSideReach(int side) = 0;         // the analysis's +0x24844, 88 bytes a side: of the other side; OPEN
  virtual int32_t OtherSideMan(int side) = 0;         // its +0x24840
  virtual float RankedSquared(int32_t man) = 0;       // the ranking by distance
  virtual float FieldHalfLength() = 0;
  virtual float GoalHalfWidth() = 0;
  virtual float Atan2(float x, float z) = 0;
  virtual float AngleBetween(float a, float b) = 0;
  virtual int LastEventNote() = 0;                    // 0x140A3E190(0), its +0x1C
  virtual bool Restricted1398(uint32_t man) = 0;      // his player record's +0x1398, OPEN
  virtual bool Find(Touch& touch, Found& found) = 0;  // 0x1406B4580: true when nothing is to be done with it

 protected:
  ~Match() = default;
};

bool MeetsTheBall(Match& m, const Numbers& n, const Asked& a, Touch& touch, Found& found, const Answer& out);

}  // namespace pes::ball_meeting
