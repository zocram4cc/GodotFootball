// Whether a man in their box is one to serve the man on the ball, who has turned away from goal (0x140645920).
#pragma once

#include <cstdint>

#include "../team_shape.hpp"

namespace pes::back_to_goal {

using shape::Vec3;

struct Pitch {
  float inner_width, box_line, far_line;
};

class Match {
 public:
  virtual uint32_t Carrier() = 0;                     // 0x140A627E0
  virtual bool HeldLongEnough() = 0;                  // 0x140A3E840 against TicksPerSecond
  virtual int8_t Forward() = 0;
  virtual Vec3 Position(uint32_t man) = 0;
  virtual float CarrierOffHeading() = 0;              // his movement against the side's heading
  virtual float OffHeading(const Vec3& from, const Vec3& to) = 0;
 protected:
  ~Match() = default;
};

bool ServesTheMan(Match& match, const Pitch& pitch, uint32_t man);

}  // namespace pes::back_to_goal
