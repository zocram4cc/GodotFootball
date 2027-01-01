// PES's 0x140510A70: (the match's AI, frames) -> is one of the two listed men of the restart that near the end of his motion?
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "side_man.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A6E320)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::side_man;

enum { RAX = 0, RDX = 2, RSP = 4 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kPlayingRules = 0x116C, kRulesState = 0x1554, kRulesMen = 0x173C;
constexpr int kAtRestart = 3;  // of the rules (OPEN)
constexpr uint64_t kMotionFrame = 0x1A, kMotionFrames = 0x1C;  // of a man's record, two bytes each

bool AboutToEnd(PesState& s, uint32_t frames) {
  const uint64_t rules = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules);
  if (At<int32_t>(rules + kPlayingRules) != kAtRestart || At<int32_t>(rules + kRulesState) != kRestartOfTwo) return false;
  for (int k = 0; k < kListed; ++k) {
    const uint32_t man = At<uint32_t>(rules + kRulesMen + 4 * k);
    if (man > 21) continue;
    const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, At<uint64_t>(kMatchMain), man);
    if (!CallFromPesFrame<bool>(s, pes_fn_140A6E320, int64_t(At<int8_t>(record + 1)))) continue;
    const uint16_t at = At<uint16_t>(record + kMotionFrame), end = At<uint16_t>(record + kMotionFrames);
    if (at >= end || int32_t(end - at) <= int32_t(frames)) return true;
  }
  return false;
}

void ListedAboutToEnd(PesState& s) {
  const uint32_t frames = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x38;
  const bool yes = AboutToEnd(s, frames);
  s.gpr[RSP] += 0x38;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140510A70, ListedAboutToEnd, 1)
