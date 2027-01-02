// 0x140671440: is a spot, measured (measure.hpp), ruled out for a man out wide. The rule; what it asks of PES's match is RuleMatch (ruled_out_adapter.cpp).
#pragma once
#include <cstdint>

#include "measure.hpp"
#include "numbers.hpp"

namespace pes::spot_measure {

class RuleMatch {
 public:
  virtual float BoxHalfWidth() = 0;
  virtual float HalfWidth() = 0;  // the field's +0x04
  virtual const Vec3& Ball() = 0;
  virtual float SideHeading(int side) = 0;
  virtual bool Check5A0D20(uint32_t man) = 0;  // OPEN
  virtual const Vec3& Place(uint32_t man) = 0;
  virtual float Direction(const Vec3& from, const Vec3& to) = 0;  // 0x140439EF0, degrees
  virtual float AngleBetween(float a, float b) = 0;
  virtual uint32_t OtherSide() = 0;  // 0x140456EA0
  virtual bool OnPitch(uint32_t man) = 0;

 protected:
  ~RuleMatch() = default;
};

bool SpotRuledOut(RuleMatch& m, const Numbers& n, uint32_t man, const Measure& measure, const Vec3& spot);

}  // namespace pes::spot_measure
