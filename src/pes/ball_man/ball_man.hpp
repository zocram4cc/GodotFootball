// The man with the ball; with nobody on it, the man of the other side who is going for it. No address of PES's here (pes_adapter.cpp).
#pragma once
#include <cstdint>

namespace pes::ball_man {

inline constexpr uint32_t kPlayers = 22, kNobody = 255;

class Match {
 public:
  virtual uint32_t ManOnTheBall() = 0;
  virtual uint32_t ManForTheBall(int side) = 0;
  virtual int Action(uint32_t player) = 0;  // the motion of his body
};

uint32_t ManOnOrForTheBall(Match& match, uint32_t side);

}  // namespace pes::ball_man
