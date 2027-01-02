// Between PES's match and rules.hpp (0x1405948D0): (the match's AI, the man) -> yes or no.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A62D90) X(1404C8E60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::Main;
using namespace pes::in_front_by_the_ball;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's
constexpr uint64_t kTeamManWords = 0x8828, kManWordStride = 8;
constexpr uint64_t kFieldGoalAreaHalfWidth = 0x14, kFieldBoxLine = 0x18;

bool IsHeThere(PesState& s, uint64_t teams, uint32_t man) {
  const Numbers& n = kPes;
  if (CallFromPesFrame<int32_t>(s, pes_fn_140A62D90, teams, man, 0) != n.answer_asked) return false;
  const int side = man >= 11 && man < 22;
  const uint64_t team = pes::touch::TeamOf(s, side);
  if (At<int32_t>(team + kTeamManWords + kManWordStride * uint64_t(man < 22 ? man % 11 : 0)) != n.word_asked) return false;
  const auto& at = pes::touch::MotionOf(s, man).at;
  const uint64_t field = At<uint64_t>(Main() + pes::touch::kMainField);
  if (!IsInFrontOfGoal(At<int8_t>(team + pes::touch::kTeamForward), at.x, at.z, At<float>(field + kFieldBoxLine),
                       At<float>(field + kFieldGoalAreaHalfWidth)))
    return false;
  return !(CallFromPesFrame<float>(s, pes_fn_1404C8E60, At<uint64_t>(teams + pes::touch::kTeamsAnalysis), man) > n.ball_squared);
}

void Asked(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  const bool there = IsHeThere(s, teams, man);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = there;
}

}  // namespace

PES_REPLACE_ANSWERS(1405948D0, Asked, 1)
