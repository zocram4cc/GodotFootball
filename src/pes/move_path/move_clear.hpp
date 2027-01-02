// 0x14212E970: whether the man with the ball may make move 6 on a course. Free of PES's memory.
#pragma once
#include <cstdint>

#include "move_path.hpp"

namespace pes::move_path {

class Clear {
 public:
  virtual float HisSpeed() = 0;        // INF: 0x140477130, km/h
  virtual int StateRank() = 0;         // OPEN: 0x140A58320
  virtual float HisCourse() = 0;       // degrees
  virtual float Turn(float from, float to) = 0;
  virtual bool NeedNotBeSoon() = 0;    // OPEN: byte +0x6C of the asker's plan
  virtual uint32_t TicksAhead() = 0;   // INF: +0x3C of the asker's plan
  virtual float FramesPerSecond() = 0;
  virtual Path PathOfMoveSix(float course) = 0;
  virtual float Distance(const Vec3& a, const Vec3& b) = 0;
  virtual float RoomFrom(const Vec3& place, float course) = 0;  // INF: 0x140A4DDC0, metres
  virtual uint32_t OtherSideBase() = 0;                         // 0 or 11
  virtual bool IsOnThePitch(uint32_t player) = 0;
  virtual Vec3 PlaceIn(uint32_t player, uint32_t ticks) = 0;    // at his present pace

 protected:
  ~Clear() = default;
};

bool MoveSixIsClear(Clear& match, float course, uint32_t left_out);

}  // namespace pes::move_path
