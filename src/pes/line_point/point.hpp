// A point on the other side's offside line for this man, by the channel his order names. No address of PES's here (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "../ball_flight/pes_memory.hpp"
#include "../vectors.hpp"

namespace pes::line_point {

using ball_flight::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;

// The order's word for the channel. The names say what the code does with it (INF).
enum Channel : int32_t { kOwnLane = 0, kDrawnIn = 1, kByTheTouchline = 2, kBesideTheGoalArea = 3, kByTheBall = 4 };

class Match {
 public:
  virtual float FpsAsFloat() = 0;
  virtual Vec3 Position(uint32_t player) = 0;
  virtual Vec3 MovePerTick(uint32_t player) = 0;
  virtual Vec3 Ball() = 0;
  virtual float OffsideLine(int side) = 0;
  virtual int RunKind(uint32_t number) = 0;       // team +0xA2A0, OPEN; 30 is the order that names a channel
  virtual int32_t ChannelOf(uint32_t number) = 0;
  virtual float ChannelSide(uint32_t number) = 0;  // order +0x2A4: -1 or 1 across, INF
  virtual bool MayStepOff(uint32_t player) = 0;    // 0x1405A09E0, OPEN
  virtual bool MayNotStepOff(uint32_t player) = 0; // 0x1405A9820, OPEN
  virtual float BearingOfLineWith(uint32_t player) = 0;
  virtual void Step(Vec3& point, float heading, float length_m) = 0;
  virtual float HalfWidth() = 0;                   // field +0x04
  virtual float GoalAreaHalfWidth() = 0;
  virtual void KeepOnThePitch(Vec3& point, const Vec3& from) = 0;  // 0x140A54560
};

void PointOnTheLine(Match& match, Vec3& out, uint32_t man);

}  // namespace pes::line_point
