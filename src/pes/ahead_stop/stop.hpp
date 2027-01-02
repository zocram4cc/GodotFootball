// Is a run ahead of the ball (asked by 0x140664EE0) over? No address of PES's here: the match is asked through Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "../vectors.hpp"
#include "numbers.hpp"

namespace pes::ahead_stop {

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;

// What the caller keeps of the run, as it lies (OPEN).
struct Flags {
  uint8_t over, small_ends, unknown_02, first_of_two, second_of_two;
};

class Match {
 public:
  virtual bool CanStillPlay(uint32_t player) = 0;   // 0x140A534A0 (OPEN)
  virtual float Value() = 0;                        // the record's +0x18 (OPEN)
  virtual float AttackHeading() = 0;
  virtual Vec3 Place(uint32_t player) = 0;
  virtual Vec3 BallPlace() = 0;
  virtual float BearingFromBall(uint32_t player) = 0;
  virtual float Turn(float from, float to) = 0;     // signed degrees
  virtual float BoxLine() = 0;                      // the pitch's +0x18
  virtual float Forward() = 0;                      // 1 or -1
  virtual bool IsBeyondTheirLine(uint32_t player, float margin) = 0;  // the analysis' line against him
  virtual bool IsBeyondTheOtherLine(uint32_t player, float margin) = 0;  // 0x140A513A0's line against him (OPEN)
  virtual bool NearestOpponent(uint32_t player, float& squared) = 0;  // false: none listed
  virtual uint32_t Carrier() = 0;
  virtual bool OpponentTheWayFromTheBall(float cone, float reach) = 0;  // 0x140A4FEA0 up our attack
  virtual float Facing(uint32_t player) = 0;
};

bool IsOver(Match& m, uint32_t player, const Flags& flags, const Numbers& n);

}  // namespace pes::ahead_stop
