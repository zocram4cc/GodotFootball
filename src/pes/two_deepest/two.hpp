// The two men of a side furthest back, the very last one (the keeper, as a rule) left out. No address of PES's here (pes_adapter.cpp).
#pragma once
#include <cstdint>

namespace pes::two_deepest {

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11, kNobody = 255;

class Match {
 public:
  virtual bool IsOnThePitch(uint32_t player) = 0;
  virtual float Along(uint32_t player) = 0;               // metres up the pitch, the way the asked side attacks
  virtual void Enter(uint32_t player, float along) = 0;   // into PES's list, under his own side
  virtual void Sort() = 0;
  virtual uint32_t AtRank(uint32_t rank) = 0;             // of the asked side
};

// `first` and `second` are left as they are when there is nobody for them.
void TwoDeepest(Match& match, int32_t side, uint32_t& first, uint32_t& second);

}  // namespace pes::two_deepest
