// A run into the room beside a mate, for the man the latest ball event names (0x140603370).
#pragma once

#include <cstdint>

#include "../team_shape.hpp"

namespace pes::run_beside {

using shape::Vec3;

struct Scene {
  int8_t forward;
  float box_line, ball_z;
  float their_line, own_line;  // of the analysis: the other side's and his own
};

class Match {
 public:
  virtual uint32_t Mate() = 0;                                      // 0x1405969B0
  virtual Vec3 Position(uint32_t man) = 0;
  virtual bool Past(float a, float b, float slack) = 0;             // 0x140A4C720, along the side's attack
  virtual bool ManPast(float slack) = 0;                            // 0x140A4C9A0, of the man himself
  virtual bool InCone(uint32_t who, const Vec3& from, float heading, float cone, float reach) = 0;  // 0x140A53DA0
  virtual uint8_t AroundPlace(const Vec3& place, float radius) = 0;  // 0x140A4F720
  virtual uint8_t InTheWay(const Vec3& from, float heading, float cone, float reach) = 0;           // 0x140A4FEA0
  virtual float Angle(float dx, float dz) = 0;                      // 0x140A92D40
  virtual bool Order(const Vec3& place) = 0;                        // 0x14059ED10
 protected:
  ~Match() = default;
};

// `place` is where the order's target is built, in PES's memory. The man must already be the one the event names.
bool RunBeside(Match& match, const Scene& scene, uint32_t man, Vec3& place);

}  // namespace pes::run_beside
