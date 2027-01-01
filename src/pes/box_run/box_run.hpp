// The rule, free of PES's memory. Man = 0..21; a number above 21 is nobody.
#pragma once
#include <cstdint>

#include "../touch_memory.hpp"

namespace pes::box_run {

using Vec3 = pes::touch::Vec3;
inline constexpr uint32_t kPlayers = pes::touch::kPlayers, kTeamSize = pes::touch::kTeamSize;

class Match {
 public:
  virtual uint32_t Man() const = 0;
  virtual float Forward() = 0;  // +1 or -1 along x
  virtual float Heading() = 0;  // degrees, of his side's attack
  virtual float BoxLine() = 0;
  virtual float BoxHalfWidth() = 0;
  virtual Vec3 Ball() = 0;
  virtual Vec3 Position(uint32_t player) = 0;
  virtual bool Flag() = 0;             // OPEN: 0x140615180
  virtual uint32_t RunsOff() = 0;      // INF: the man he runs off, 0x1406138B0
  virtual bool HeldToHisPlace() = 0;   // INF: 0x140A63950
  virtual float PlannedZ() = 0;        // of his planned place
  virtual uint32_t Mate(int at) = 0;   // his side's men in the order of 0x140A714E0
  virtual bool IsBeyond(uint32_t player, float margin) = 0;
  virtual bool IsToldNotToAsk() = 0;   // OPEN: analysis +0x24D38 and his bit of +0x24D44
  virtual bool FarPointIsTaken() = 0;  // INF: 0x1405A3080 of their line at the ball's z
  virtual uint32_t NearestOpponent() = 0;
  virtual float HisSpeed() = 0;                          // metres a tick
  virtual float FramesPerSecond() = 0;
  virtual Vec3 Ahead(int ticks, float speed) = 0;        // where he gets to
  virtual bool CanTakePart() = 0;
  virtual bool IsPast(float of, float than, float margin) = 0;
  virtual uint32_t TicksTo(uint32_t player, const Vec3& point) = 0;
  virtual Vec3 Aim(uint32_t player) = 0;
  virtual Vec3 Velocity(uint32_t player) = 0;            // metres a tick
  virtual float Atan2(float along_x, float along_z) = 0;
  virtual float Turn(float from, float to) = 0;
  virtual int GaitOf(uint32_t player) = 0;               // OPEN: 0x140A6E6B0
  virtual int RankOfHisState(uint32_t player) = 0;       // OPEN: 0x140A58320
  virtual float DistanceSquared(uint32_t a, uint32_t b) = 0;
  virtual bool LastA(uint32_t player) = 0;               // OPEN: 0x140612D70
  virtual bool LastB(uint32_t player) = 0;               // OPEN: 0x140616CB0
  virtual bool LastC(uint32_t player) = 0;               // OPEN: 0x140616490

 protected:
  ~Match() = default;
};

// 0x140615AC0: may he make this run in the box?
bool MayRunInTheBox(Match& match);

}  // namespace pes::box_run
