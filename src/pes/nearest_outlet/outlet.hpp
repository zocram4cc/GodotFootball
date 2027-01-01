// Whether a midfielder is the one nearest the man on the ball who offers himself beside him (0x140611EE0).
#pragma once

#include <cstdint>

#include "../team_shape.hpp"

namespace pes::nearest_outlet {

using shape::Vec3;

class Match {
 public:
  virtual uint32_t Listed(int i) = 0;           // the analysis' list for the man on the ball
  virtual int32_t Role(uint32_t man) = 0;
  virtual float MeasureOf(uint32_t man) = 0;    // that list's measure of him (squared distance)
  virtual float OffHeading(uint32_t man) = 0;   // of the carrier's heading from the bearing to him
  virtual Vec3 Position(uint32_t man) = 0;
 protected:
  ~Match() = default;
};

bool IsTheOne(Match& match, uint32_t man, const Vec3& carrier);

}  // namespace pes::nearest_outlet
