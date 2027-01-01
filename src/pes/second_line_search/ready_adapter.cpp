// 0x140593290 as PES calls it: (match AI, side).
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "ready.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A627E0) X(1405969B0) X(140A3E190) X(140A48910) X(140A6E340) X(140A489F0) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::Main;
namespace search = pes::second_line_search;
enum { RAX = 0, RCX = 1, RDX = 2 };

constexpr uint64_t kTeamNamedMan = 0x78, kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0, kAnalysisMan = 0x2483C, kAnalysisRanks = 0x247BE,
                   kAnalysisNumbers = 0x24710, kMainMatch = 0x270, kMatchFrame = 0x1198, kEventFrame = 0x10, kPadWord14 = 0x14,
                   kBodyAction = 0x5D0;

class Ask final : public search::Ready {
 public:
  Ask(PesState& s, uint64_t match_ai, int side) : s_(s), match_ai_(match_ai), side_(side) {}

  int ManOnTheBall() override {
    CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);  // PES asks for the team here and uses nothing of it
    return CallFromPesFrame<int>(s_, pes_fn_140A627E0, match_ai_, 0);
  }
  int AnalysisMan() override { return At<int32_t>(Analysis() + kAnalysisMan); }
  int TeamNamedMan() override { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kTeamNamedMan); }
  int Passer() override { return CallFromPesFrame<int>(s_, pes_fn_1405969B0, match_ai_, side_); }
  float RankedNumber(int man) override {
    const uint64_t analysis = Analysis();
    const uint32_t rank = At<uint8_t>(analysis + kAnalysisRanks + man) + (man >= 11 ? 11 : 0);
    return At<float>(analysis + kAnalysisNumbers + 8 * uint64_t(rank));
  }
  int FramesSinceTheLatestEvent() override {
    const uint64_t event = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(match_ai_ + kEventsOfMatchAi), 0);
    return int32_t(At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame) - At<uint32_t>(event + kEventFrame));
  }
  int RecordByte(int man) override { return At<int8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), man) + 1); }
  bool ByteAnswers(int value) override { return CallFromPesFrame<bool>(s_, pes_fn_140A6E340, value); }
  int PadWord14(int man) override { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), man) + kPadWord14); }
  int Action(int man) override { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man) + kBodyAction); }

 private:
  uint64_t Analysis() const { return At<uint64_t>(match_ai_ + kAnalysisOfMatchAi); }

  PesState& s_;
  const uint64_t match_ai_;
  const int side_;
};

void SidesManReady(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  const int side = int(uint32_t(s.gpr[RDX]));
  Ask ask(s, s.gpr[RCX], side);
  const search::ReadyNumbers numbers;
  s.gpr[RAX] = search::IsTheSidesManReady(ask, side, numbers);
}

}  // namespace

PES_REPLACE_ANSWERS(140593290, SidesManReady, 1)
