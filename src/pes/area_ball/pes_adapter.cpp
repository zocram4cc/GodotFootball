// Between PES's match and ball.hpp.
#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "ball.hpp"

#define PES_FUNCTIONS(X) X(140A3E190) X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::area_ball;
using pes::At;

enum Register { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kData = 0x1436F3DC8, kDataField = 0x2AA8, kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;
constexpr uint64_t kCtxMan = 0x04, kCtxTeams = 0x38, kTeamsAnalysis = 0x18, kTeamsEvents = 0xE0, kBallX = 0x2482C, kBallZ = 0x24834,
                   kTeamForward = 0x254;

struct BallInPes : Questions {
  PesState& s;
  const uint64_t ctx;
  uint64_t record = 0, analysis = 0, field = 0, team = 0;
  BallInPes(PesState& state, uint64_t c) : s(state), ctx(c) {
    record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(At<uint64_t>(ctx + kCtxTeams) + kTeamsEvents), 0);
  }
  int32_t First() override { return At<int32_t>(record); }
  int32_t At40() override { return At<int32_t>(record + 0x40); }
  int32_t At1C() override { return At<int32_t>(record + 0x1C); }
  void Read() override {
    analysis = At<uint64_t>(At<uint64_t>(ctx + kCtxTeams) + kTeamsAnalysis);
    field = At<uint64_t>(s.rd(kData, 8) + kDataField);
    const int32_t man = At<int32_t>(ctx + kCtxMan);
    team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, s.rd(kData, 8), man >= 11 && man < 22 ? 1 : 0);
  }
  float BallAcross() override { return At<float>(analysis + kBallZ); }
  float BoxHalfWidth() override { return At<float>(field + kFieldBoxHalfWidth); }
  float BallAlong() override { return float(At<int8_t>(team + kTeamForward)) * At<float>(analysis + kBallX); }
  float BoxLine() override { return At<float>(field + kFieldBoxLine); }
};

// (context) -> whether
void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // one register and 0x40 bytes
  const uint64_t ctx = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  BallInPes questions(s, ctx);
  const bool in = InOurArea(questions, Numbers{});
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = in;
}

}  // namespace

PES_REPLACE_ANSWERS(1405BBD70, Ask, 1)
