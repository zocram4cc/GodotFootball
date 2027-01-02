// Whether a mate's run (kind 30) serves a ball to a place, and whose (0x1405AB380).
#pragma once

#include <cstdint>

#include "../team_shape.hpp"

namespace pes::run_for_place {

using shape::Vec3;

struct Scene {
  Vec3 ball;
  float half_width;
};

class Match {
 public:
  virtual uint32_t Passer() = 0;                  // 0x140A63020
  virtual int8_t Forward() = 0;                   // asks for the side's record
  virtual bool PasserFaces(uint32_t passer, const Vec3& place, float cone) = 0;
  virtual bool ManPast(uint32_t man, float slack) = 0;               // 0x140A4C9A0
  virtual bool Past(float a, float b, float slack) = 0;              // 0x140A4C720
  virtual Vec3 Position(uint32_t man) = 0;
  virtual bool OnPitch(uint32_t man) = 0;
  virtual int32_t RunOf(int k) = 0;
  virtual uint32_t RunTicks(int k) = 0;           // of part 0 of his run
  virtual float TicksPerSecond() = 0;             // 0x141E532D0
  virtual uint8_t Record(uint32_t man) = 0;       // 0x140A580A0
  virtual bool Excluded(uint32_t man) = 0;        // 0x140A48910, bit 3 of byte 8
  virtual uint32_t SinceTouch(uint32_t man) = 0;  // frames since the record's +0x14A8, unsigned way round
  virtual bool Busy(uint32_t man) = 0;            // 0x1405A7FE0
  virtual float Reach(uint32_t man) = 0;          // 0x14044E020
  virtual bool ViewFrom(uint32_t man, float cone, float reach) = 0;  // 0x140A4E720 along the side's heading
 protected:
  ~Match() = default;
};

// The index in his side of the mate, or -1.
int WhoRunsFor(Match& match, const Scene& scene, uint32_t man, const Vec3& place);

}  // namespace pes::run_for_place
