// How much room one opponent leaves on a line from a point (0x142118700): the record keeps the least, in per cent.
#pragma once

#include <cstdint>

#include "../team_shape.hpp"

namespace pes::room_on_line {

using shape::Vec3;

// The points PES works with, in its memory, since what is asked takes them by address.
struct Places {
  Vec3& ahead;  // where the opponent will be
  Vec3& kept;   // a copy of it
  Vec3& along;  // a point from `point` towards the target
  Vec3& near;   // the nearest to him on that stretch
};

struct Record {
  float& heading;  // +0xE0
  float reach;     // +0xEC
  float extra;     // +0xF0
  float& room;     // +0xF4
};

class Match {
 public:
  virtual float Apart(const Vec3& a, const Vec3& b) = 0;                 // 0x140A8F860
  virtual float Bearing(const Vec3& from, const Vec3& to) = 0;           // 0x140474C40
  virtual void Move(Vec3& point, float angle, float metres) = 0;         // 0x140A8F7C0, along an angle
  virtual void MoveAlongRecord(Vec3& point, float metres) = 0;           // the same along the record's heading
  virtual void MoveBack(Vec3& point, float metres) = 0;                  // along that heading turned round (0x140470D60)
  virtual bool InLane(const Vec3& from, const Vec3& to, float heading, float width, float length, float back) = 0;  // 0x140A53DF0
  virtual bool Foot(float& t, const Vec3& from, const Vec3& to, const Vec3& of) = 0;  // 0x140A91120
  virtual float OffRecordHeading(float angle) = 0;                       // 0x1404583B0
 protected:
  ~Match() = default;
};

struct Opponent {
  Vec3 at, velocity;
  uint32_t action;  // body +0x5D0
};

struct Case {
  const Vec3& point;    // the ball object's +0x40
  const Vec3& target;
  const Vec3& other;    // the first man
  uint32_t frames;
  bool keep_width;      // the tenth argument: leave out how far aside the room is lost
};

void Narrow(Match& match, const Case& c, const Opponent& him, Record& record, Places& places);

}  // namespace pes::room_on_line
