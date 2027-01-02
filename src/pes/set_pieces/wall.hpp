// The wall at a free kick: how many men, and who. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>
#include <span>

#include "takers.hpp"

namespace pes::set_pieces {

// `angle`: how far to the side the goal lies, seen from the ball, in degrees; 0 straight in front of it. `more`: what the side asked for (INF).
int MenInTheWall(const Spot& ball, float attacks, float distance, float angle, const Pitch& pitch, int more);

struct Defender {
  int player;
  bool takes_part, is_goalkeeper;
  bool is_on_the_pitch;      // as the match has it; in the training not the same as taking part
  bool is_needed_elsewhere;  // INF: he stays up front
  uint8_t height;            // INF
};
inline constexpr int kMostInTheWall = 7;

// From the front of the line-up to the back. Returns how many of them there are.
int ChooseWall(std::span<const Defender, kTeamSize> men, int wanted, bool everybody_helps, Defender (&wall)[kMostInTheWall]);

}  // namespace pes::set_pieces
