// The rule, free of PES's memory.
#pragma once
#include <cstdint>

#include "../touch_memory.hpp"

namespace pes::point_run {

using Vec3 = pes::touch::Vec3;

class Match {
 public:
  virtual uint32_t SidesManOnTheBall() = 0;
  virtual float Facing(uint32_t player) = 0;
  virtual Vec3 Position(uint32_t player) = 0;
  virtual Vec3 Ball() = 0;
  virtual float Heading() = 0;  // of his side's attack
  virtual bool IsPast(float of, float than, float margin) = 0;
  virtual float BearingBetween(uint32_t from, uint32_t to) = 0;  // of where the two stand
  virtual float BearingFromBall(const Vec3& to) = 0;
  virtual float Turn(float from, float to) = 0;
  virtual bool IsBeyond(float margin) = 0;  // 0x140A4C9A0, of him

 protected:
  ~Match() = default;
};

// 0x1406749C0
bool PointIsOn(Match& match, uint32_t man, const Vec3& point);

}  // namespace pes::point_run
