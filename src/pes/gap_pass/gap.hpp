// Whether a place lies in a gap between two of the other side who are ahead of a man (0x1405A6910).
#pragma once

#include <cstdint>

#include "../team_shape.hpp"

namespace pes::gap_pass {

using shape::Vec3;

struct Scene {
  Vec3 ball;
  float box_line;
};

class Match {
 public:
  virtual bool MayFromBack() = 0;   // 0x140A64030, asked of a man whose role is under 7
  virtual int8_t Forward() = 0;
  virtual Vec3 Position() = 0;      // the man's
  virtual float HeadingOff(const Vec3& from, const Vec3& to) = 0;  // of the side's heading from that bearing
  virtual float Line() = 0;         // 0x140599D90
  virtual bool Past(float a, float b, float slack) = 0;            // 0x140A4C720
  virtual void OrderThem() = 0;     // 0x140A714E0
  virtual uint32_t Opponent(int k) = 0;
  virtual bool LeftOut(uint32_t man) = 0;                          // 0x140A638C0
  virtual Vec3 PositionOf(uint32_t man) = 0;
  virtual bool Occupied(uint32_t opponent) = 0;                    // his side's +0x87D0 entry is set
 protected:
  ~Match() = default;
};

bool InAGap(Match& match, const Scene& scene, const Vec3& place);

}  // namespace pes::gap_pass
