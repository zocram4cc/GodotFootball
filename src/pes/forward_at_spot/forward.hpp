// Whether a forward of his side already keeps a spot by that place (0x1405A2590).
#pragma once

#include <cstdint>

#include "../team_shape.hpp"

namespace pes::forward_at_spot {

using shape::Vec3;

class Match {
 public:
  virtual uint32_t Named() = 0;               // 0x1405969B0
  virtual Vec3 Position(uint32_t man) = 0;
  virtual bool ManPast(float slack) = 0;      // 0x1405951B0, of the asking man
  virtual uint32_t Kept() = 0;                // the man the side's orders name, 255 none
  virtual bool OnPitch(uint32_t man) = 0;
  virtual int32_t Role(int k) = 0;
  virtual Vec3 Spot(int k) = 0;               // the side's +0x4B4C entry
 protected:
  ~Match() = default;
};

bool IsCovered(Match& match, int side, uint32_t man, const Vec3& place);

}  // namespace pes::forward_at_spot
