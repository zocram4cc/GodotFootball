// 0x1405A5C90: the man who plays the ball in (0x140A63020) has it to play. The rule; what it asks of PES's match is Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::ball_to_play {

inline constexpr uint32_t kPlayers = 22;

struct BallEvent {
  int32_t kind;
  int32_t at_tick;      // +0x10
  int32_t how;          // +0x38, OPEN
};

class Match {
 public:
  virtual uint32_t Passer() = 0;                  // 0x140A63020
  virtual uint8_t Doing(uint32_t man) = 0;        // 0x140A48910, byte 1
  virtual float SquaredToBall(uint32_t man) = 0;  // of the ranking by distance
  virtual float BallHeight() = 0;
  virtual float DirectionOffBall(uint32_t man) = 0;  // degrees, not signed
  virtual float BallKmh() = 0;                       // over the ground
  virtual float HisKmh(uint32_t man) = 0;
  virtual BallEvent LastEvent() = 0;                 // 0x140A3E190(0)
  virtual uint32_t Tick() = 0;                       // match +0x1198
  virtual float TicksPerSecond() = 0;

 protected:
  ~Match() = default;
};

bool HasTheBallToPlay(Match& m, const Numbers& n);

}  // namespace pes::ball_to_play
