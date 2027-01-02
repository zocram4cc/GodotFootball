// 0x14052F4F0: the men the plan sets to man marking take the nearest opponent, before anybody else is paired. One already marking keeps last
// frame's.
#include "marking.hpp"

#define PES_FUNCTIONS(X) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::marking {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kTeamPlanMarks = 0xB8BC;  // a bit a man of ours

}  // namespace

void MarkByPlan(PesState& s, Marking& marking, const Side& side, uint64_t team) {
  const uint32_t plan = At<uint32_t>(team + kTeamPlanMarks);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint32_t taker = At<uint32_t>(match + kMatchTaker), second_taker = At<uint32_t>(match + kMatchSecondTaker);
  for (int k = 0; k < kTeamSize; ++k) {
    if (!(plan >> k & 1)) continue;
    const uint32_t man = uint32_t(side.side * kTeamSize + k);
    const auto give = [&](uint32_t opponent) {  // nobody known: their first man
      const int number = IsPlayer(opponent) ? int(opponent % kTeamSize) : 0;
      marking.marked_by[number] = k;
      marking.marks[k] = number;
      marking.set_piece_bits &= ~(1 << number);
      for (int i = 0; i < kTeamSize; ++i)
        if (marking.to_mark[i] == number) marking.to_mark[i] = 255;
    };
    if (At<int32_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man) + kMotionAction) == kMark) {
      give(marking.marks_before[k]);
      continue;
    }
    const uint64_t list = At<uint64_t>(side.teams + kTeamsAnalysis) + kAnalysisNearest +
                          (int32_t(man) < 22 ? kNearestBytes * uint64_t(int64_t(int32_t(man))) : 0);  // signed, as PES
    for (int i = 0; i < kTeamSize; ++i) {
      const int opponents = side.side <= 1 ? side.side == 0 : 0;
      const uint32_t other = At<Nearest>(list + sizeof(Nearest) * (opponents * kTeamSize + i)).player;
      if (!IsPlayer(other) || At<uint8_t>(match + kMatchOnThePitch + other) == 0 || other == taker || other == second_taker) continue;
      give(other);
      break;
    }
  }
}

}  // namespace pes::marking
