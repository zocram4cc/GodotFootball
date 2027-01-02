// 0x140A4E3F0: how many of the other side stand in a cone from a man, so many ticks ahead. The rule; what it asks of PES's match is Match
// (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::cone_count {

using carrier::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeam = 11;

struct Motion {
  const Vec3* at;
  const Vec3* metres_a_tick;  // both null: PES has no motion for him
};

class Match {
 public:
  virtual Motion MotionOf(uint32_t man) = 0;
  virtual uint32_t OtherSide() = 0;                       // 0x140456EA0 of the man's side
  virtual bool Marked3F8C(uint32_t number) = 0;           // the man's own team's +0x3F8C of +0xC48, by number; OPEN
  virtual float Atan2(float x, float z) = 0;
  virtual float HalfAngleFor(float widening) = 0;         // 0x140A4C4E0 of the cone's half angle
  virtual float OffHeading(float bearing) = 0;            // 0x140481B00 of the cone's heading

 protected:
  ~Match() = default;
};

struct Cone {
  float length_m, nearest_m;
  uint8_t ticks_ahead;
  bool everyone;  // else only by the numbers 0x3F8C marks
};

inline uint8_t CountInCone(Match& m, const Numbers& n, uint32_t man, const Cone& cone) {
  constexpr float kTurn = 6.2831854820251465f, kDegrees = 57.2957763671875f;
  const Motion mine = m.MotionOf(man);
  if (!mine.at) return 0;
  const float ticks = float(int32_t(cone.ticks_ahead));
  const float x = ticks * mine.metres_a_tick->x + mine.at->x, z = ticks * mine.metres_a_tick->z + mine.at->z;
  const uint32_t first = m.OtherSide() * kTeam;
  uint8_t count = 0;
  for (uint32_t k = 0; k < kTeam; ++k) {
    const uint32_t other = first + k;
    if (other >= kPlayers || (!cone.everyone && !m.Marked3F8C(k))) continue;
    const Motion his = m.MotionOf(other);
    if (!his.at) continue;
    const float hx = ticks * his.metres_a_tick->x + his.at->x, hz = ticks * his.metres_a_tick->z + his.at->z;
    const float dx = x - hx, dz = z - hz;
    const float squared = dz * dz + dx * dx;
    if (cone.nearest_m * cone.nearest_m >= squared || squared >= cone.length_m * cone.length_m) continue;
    float bearing = 0.0f;
    if (!(hz == z && hx == x)) {
      bearing = m.Atan2(hx - x, hz - z);
      if (0.0f > bearing) bearing += kTurn;
      bearing *= kDegrees;
    }
    const float half = m.HalfAngleFor(n.widening);
    if (m.OffHeading(bearing) > half) continue;
    ++count;
  }
  return count;
}

}  // namespace pes::cone_count
