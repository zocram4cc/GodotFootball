// Between PES's match and weight.hpp.
#include <bit>

#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "weight.hpp"

#define PES_FUNCTIONS(X) X(141E5D4C0) X(140A48A30) X(140A72FB0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::place_weight;
using pes::At;

enum Register { RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kData = 0x1436F3DC8, kDataField = 0x2AA8, kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;
constexpr uint64_t kCtxTeams = 0x00, kCtxConstants = 0x08, kCtxSide = 0x10, kTeamsAnalysis = 0x18, kBallX = 0x2482C, kBallZ = 0x24834;
constexpr uint64_t kTeamForward = 0x254, kSettingsWidth = 0x20;
constexpr uint32_t kSettingsAsked = 187;

struct WeightInPes : Questions {
  PesState& s;
  const uint64_t ctx, place;
  uint64_t field = 0, settings = 0;
  int8_t forward = 0;
  WeightInPes(PesState& state, uint64_t c, uint64_t p) : s(state), ctx(c), place(p) {
    field = At<uint64_t>(Data() + kDataField);
    settings = pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, At<uint64_t>(ctx + kCtxConstants), kSettingsAsked);
    forward = At<int8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), At<uint32_t>(ctx + kCtxSide)) + kTeamForward);
  }
  uint64_t Data() { return s.rd(kData, 8); }
  float Forward() override { return float(forward); }
  float X() override { return At<float>(place); }
  float Z() override { return At<float>(place + 8); }
  float BoxLine() override { return At<float>(field + kFieldBoxLine); }
  float BoxHalfWidth() override { return At<float>(field + kFieldBoxHalfWidth); }
  float WidthShare() override { return At<float>(settings + kSettingsWidth); }
  float BallPart() override {
    const uint64_t analysis = At<uint64_t>(At<uint64_t>(ctx + kCtxTeams) + kTeamsAnalysis);
    return pes::CallFromPesFrame<float>(s, pes_fn_140A72FB0, At<uint64_t>(Data() + kDataField), Numbers{}.ball_kind,
                                        At<float>(analysis + kBallX), At<float>(analysis + kBallZ), Numbers{}.ball_reach_m);
  }
};

// (context, place) -> 0 to 1, in xmm0
void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0x68;  // one register and 0x60 bytes
  const uint64_t ctx = s.gpr[RCX], place = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  WeightInPes questions(s, ctx, place);
  const float worth = Worth(questions, Numbers{});
  s.gpr[RSP] += kBelow;
  s.xmm[0][0] = std::bit_cast<uint32_t>(worth);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS(14062EDC0, Ask, pes::kAnswersAFloat)
