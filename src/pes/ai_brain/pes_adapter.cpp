// Between PES's match and brain.hpp: a man's brain (0x1421019D0) and the reading of its answer (0x142101930), both asked by the choice of his action
// (0x14092C9F0).
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "../think_memory.hpp"
#include "brain.hpp"

#define PES_FUNCTIONS(X) X(142111DB0) X(1421128D0) X(142110D30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::think;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kAtTheBallAction = 0x08, kAttackingPart = 0x4228, kAttackingAction = 0x4230, kDefendingPart = 0x4240, kDefendingAction = 0x4248,
                   kAsAttacker = 0x4259, kAtTheBallAnswered = 0x425A;
constexpr uint64_t kBrainBytes = 0x4260;
constexpr uint64_t kRecordWritten = 0x1390, kRecordWrittenBytes = 0x20;  // what the part with the ball leaves in the man's record

class Side : public Match {
 public:
  using Match::Match;
  bool IsKeeper(uint32_t n) { return At<int32_t>(TeamOf(side_) + kTeamPositions + 4 * NumberOf(n)) == 0; }
  bool PlayedLast() { return At<int32_t>(Event(0) + kEventName) == side_; }
};

// (the brain, his turn, whether his side has the ball, a record of his)
void Think(PesState& s) {
  const uint64_t brain = s.gpr[RCX], turn_at = s.gpr[RDX], record = s.gpr[R9];
  const Turn& turn = At<Turn>(turn_at);
  Side side(s, turn.teams, SideOf(turn.player));
  const bool has_it = uint8_t(s.gpr[R8]) != 0;
  At<uint8_t>(brain + kAsAttacker) = has_it;  // written before he is looked up, as PES does
  const bool keeper = side.IsKeeper(turn.player);
  const bool attacker = pes::ai_brain::ThinksAsAttacker(has_it, keeper, keeper && side.PlayedLast());
  At<uint8_t>(brain + kAsAttacker) = attacker;
  if (attacker) Call(s, pes_fn_142111DB0, brain + kAttackingPart, turn_at, record);
  else Call(s, pes_fn_1421128D0, brain + kDefendingPart, turn_at);
  At<uint8_t>(brain + kAtTheBallAnswered) = 0;
  if (Call<bool>(s, pes_fn_142110D30, brain, turn_at)) At<uint8_t>(brain + kAtTheBallAnswered) = 1;
}

// (the brain) -> the action
void ReadAnswer(PesState& s) {
  const uint64_t brain = s.gpr[RCX];
  s.gpr[RAX] = uint32_t(pes::ai_brain::Answer(At<uint8_t>(brain + kAtTheBallAnswered) != 0, At<int32_t>(brain + kAtTheBallAction), At<uint8_t>(brain + kAsAttacker) != 0,
                                              At<int32_t>(brain + kAttackingAction), At<int32_t>(brain + kDefendingAction)));
}

}  // namespace

PES_REPLACE(1421019D0, Think, {s.gpr[RCX], kBrainBytes}, {s.gpr[R9] + kRecordWritten, kRecordWrittenBytes})
PES_REPLACE_ANSWERS(142101930, ReadAnswer, 4)
