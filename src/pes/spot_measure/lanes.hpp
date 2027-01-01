// 0x140670E20: do the other side's marks leave the way across to a spot as it is (asked by 0x140664EE0). The rule; what it asks of PES's match is
// LaneMatch (lanes_adapter.cpp).
#pragma once
#include <cstdint>

#include "measure.hpp"

namespace pes::spot_measure {

struct LaneNumbers {
  float seconds_ahead = 0.30000001192092896f;
  float heading_off_deg = 80.0f;
  uint8_t low_mark = 50;  // OPEN: the scale of 0x140A7B2C0's bytes
};

inline constexpr LaneNumbers kStockLanes{};

class LaneMatch {
 public:
  virtual float SideHeading(int side) = 0;     // of the side asked for
  virtual const Vec3& Place() = 0;             // the man's
  virtual Vec3 Velocity() = 0;                 // his
  virtual float TicksPerSecond() = 0;
  virtual float OtherLine(int side) = 0;       // 0x140599D90
  virtual int8_t Forward(int side) = 0;
  virtual bool Past(float a, float b, uint8_t forward, float slack) = 0;  // 0x140A4C720
  virtual float Atan2(float x, float z) = 0;
  virtual float AngleBetween(float a, float b) = 0;
  virtual const Vec3& Ball() = 0;
  virtual uint8_t LaneOf(const Vec3& at) = 0;  // 0x140A71560 across the field's half width
  virtual uint8_t Mark(int side, uint8_t lane) = 0;  // 0x140A7B2C0 of the analysis's +0x25378

 protected:
  ~LaneMatch() = default;
};

bool WayAcrossHolds(LaneMatch& m, const LaneNumbers& n, int asked_side, uint32_t man, const Vec3& spot);

}  // namespace pes::spot_measure
