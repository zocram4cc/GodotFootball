// The nearest man of a side in a ring around a point and within a cone about a bearing. No address of PES's here (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "../ball_flight/pes_memory.hpp"
#include "../vectors.hpp"

namespace pes::ring_man {

using ball_flight::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11, kNobody = 255;
inline constexpr float kWidthArgument = 2.0f;   // what PES's cone rule is handed, OPEN
inline constexpr float kNoDistance = 10000.0f;  // the sort value of an empty entry

class Match {
 public:
  virtual bool Where(uint32_t player, Vec3& at) = 0;                   // no when PES has no record of him
  virtual float BearingTo(const Vec3& from, uint32_t player) = 0;
  virtual float HalfWidth() = 0;                                       // 0x140A4C4E0, degrees either side
  virtual void Enter(uint32_t number, uint32_t player, float value) = 0;  // the list PES sorts
  virtual uint32_t FirstSorted() = 0;
};

uint32_t Nearest(Match& match, int32_t side, const Vec3& point, const float& bearing, float least_m, float most_m);

}  // namespace pes::ring_man
