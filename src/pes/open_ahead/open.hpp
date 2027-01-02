// Whether the place a man is to be at is open to a ball (0x14068A8C0): the passer free to look there, and no near opponent nearer to it.
#pragma once

#include <cstdint>

#include "../team_shape.hpp"

namespace pes::open_ahead {

using shape::Vec3;

class Match {
 public:
  virtual Vec3 Position(uint32_t man) = 0;
  virtual bool ManPast(float slack) = 0;                    // 0x140A4C9A0
  virtual Vec3 PlaceToBe() = 0;                             // 0x140596C30
  virtual uint32_t Passer() = 0;                            // 0x1405969B0
  virtual float PasserPressed(uint32_t passer) = 0;         // 0x1404C8E60
  virtual float Angle(float dx, float dz) = 0;              // 0x140A92D40
  virtual bool SomeoneInView(uint32_t passer, float heading) = 0;  // 0x140A4E720
  virtual uint32_t NearOpponent(int i) = 0;                 // the analysis' list for the man
  virtual float Apart(uint32_t opponent) = 0;               // 0x1404C8EA0
  virtual float OffHeading(uint32_t opponent) = 0;          // of the side's heading from the bearing to him
 protected:
  ~Match() = default;
};

bool IsOpen(Match& match, const Vec3& ball, float half_width, uint32_t man);

}  // namespace pes::open_ahead
