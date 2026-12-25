// Where PES keeps a player's dice.
#pragma once
#include "../pes_call.hpp"
#include "dice.hpp"

namespace pes {

inline constexpr uint64_t kBodyDice = 0x32E0;  // of the AnimePlayer: the third seed of the generator at +0x32D0

inline Dice DiceOf(uint64_t body) { return Dice(At<uint32_t>(body + kBodyDice)); }

}  // namespace pes
