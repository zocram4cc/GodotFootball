// The three ways PES's own functions throw a player's dice, by hand. (player's body, sides or percent)
#include "../dice.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

namespace {

enum { RAX = 0, RCX = 1, RDX = 2 };
constexpr uint64_t kDice = 0x32D0;  // of the AnimePlayer

pes::Dice& HisDice(const PesState& s) { return pes::At<pes::Dice>(s.gpr[RCX] + kDice); }

void Roll(PesState& s) { s.gpr[RAX] = uint32_t(HisDice(s).Roll(int(s.gpr[RDX]))); }
void RollEitherSide(PesState& s) { s.gpr[RAX] = uint32_t(HisDice(s).RollEitherSide(int(s.gpr[RDX]))); }
void Chance(PesState& s) { s.gpr[RAX] = HisDice(s).Chance(int(s.gpr[RDX])); }

}  // namespace

PES_REPLACE_ANSWERS(1406E6BF0, Roll, 4, {s.gpr[RCX] + kDice, sizeof(pes::Dice)})
PES_REPLACE_ANSWERS(1406EAA10, RollEitherSide, 4, {s.gpr[RCX] + kDice, sizeof(pes::Dice)})
PES_REPLACE_ANSWERS(1406EBF30, Chance, 1, {s.gpr[RCX] + kDice, sizeof(pes::Dice)})
