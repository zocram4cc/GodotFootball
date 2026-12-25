// The three ways PES's own functions throw a player's dice, by hand. (player's body, sides or percent)
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "pes_memory.hpp"

namespace {

enum { RAX = 0, RCX = 1, RDX = 2 };

void Roll(PesState& s) { s.gpr[RAX] = uint32_t(pes::DiceOf(s.gpr[RCX]).Roll(int(s.gpr[RDX]))); }
void RollEitherWay(PesState& s) { s.gpr[RAX] = uint32_t(pes::DiceOf(s.gpr[RCX]).RollEitherWay(int(s.gpr[RDX]))); }
void Chance(PesState& s) { s.gpr[RAX] = pes::DiceOf(s.gpr[RCX]).Chance(int(s.gpr[RDX])); }

}  // namespace

PES_REPLACE_ANSWERS(1406E6BF0, Roll, 4, {s.gpr[RCX] + pes::kBodyDice, sizeof(uint32_t)})
PES_REPLACE_ANSWERS(1406EAA10, RollEitherWay, 4, {s.gpr[RCX] + pes::kBodyDice, sizeof(uint32_t)})
PES_REPLACE_ANSWERS(1406EBF30, Chance, 1, {s.gpr[RCX] + pes::kBodyDice, sizeof(uint32_t)})
