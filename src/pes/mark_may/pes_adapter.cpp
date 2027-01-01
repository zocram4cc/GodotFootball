// Between PES's match and may.hpp. 0x140527E10: (record, side, team orders, opponent, defender, parked, lone, urgent) -> whether.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "may.hpp"

#define PES_FUNCTIONS(X)                                                                                                                 \
  X(140A48A30) X(140A48A10) X(141E5D4C0) X(141E532D0) X(140A3C9B0) X(14062C400) X(140A63950) X(14052C440)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kBelow = 0x68;  // seven registers and 0x30 bytes
constexpr uint64_t kSideMatchAi = 0x0, kSideRandom = 0x8, kSideIndex = 0x10, kMainMatch = 0x270, kMatchPlay = 0x116C, kMatchRestart = 0x1554,
                   kMainPitch = 0x2AA8, kPitchInnerWidth = 0x1C, kAnalysisOfMatchAi = 0x18, kAnalysisBallX = 0x2482C, kBodyX = 0x55C,
                   kBodyZ = 0x564, kTeamRuns = 0xA2A0, kTeamRoles = 0x4C00, kTeamDefender = 0x4B40, kTeamTarget = 0xB8D0,
                   kTeamSpotZ = 0x4B54;

class Match final : public pes::mark_may::Match {
 public:
  Match(PesState& s, uint64_t side, uint64_t orders, uint64_t team, uint64_t match, uint64_t body, uint32_t opponent, uint32_t man,
        bool urgent)
      : s_(s), side_(side), orders_(orders), team_(team), match_(match), body_(body), opponent_(opponent), man_(man),
        k_(man <= 21 ? man % 11 : 0), urgent_(urgent) {}
  bool Barred() override { return CallFromPesFrame<bool>(s_, pes_fn_140A3C9B0, match_, man_); }
  int32_t Run() override { return At<int32_t>(orders_ + kTeamRuns + 4 * k_); }
  int32_t Role() override { return At<int32_t>(team_ + kTeamRoles + 4 * k_); }
  bool MustBeMarked() override { return CallFromPesFrame<bool>(s_, pes_fn_14062C400, At<uint64_t>(side_ + kSideMatchAi), opponent_); }
  bool Concept() override {
    Side();
    return CallFromPesFrame<bool>(s_, pes_fn_140A63950, At<uint64_t>(side_ + kSideMatchAi), At<uint32_t>(side_ + kSideIndex), 11, 255);
  }
  bool IsUrgent() override { return urgent_; }
  bool IsTheNamedDefender() override { return At<uint32_t>(team_ + kTeamDefender) == man_; }
  bool IsTheNamedTarget() override { return At<uint32_t>(Side() + kTeamTarget) == opponent_; }
  bool TargetCentral() override { return !(std::fabs(At<float>(body_ + kBodyZ)) > InnerWidth()); }
  bool SpotCentral() override { return InnerWidth() + pes::mark_may::kSpotSlack_m > std::fabs(At<float>(team_ + kTeamSpotZ + 12 * k_)); }
  bool BallFar() override {
    const uint64_t analysis = At<uint64_t>(At<uint64_t>(side_ + kSideMatchAi) + kAnalysisOfMatchAi);
    return pes::mark_may::kBallFar_m <= std::fabs(At<float>(analysis + kAnalysisBallX) - At<float>(body_ + kBodyX));
  }
  bool Also() override { return CallFromPesFrame<bool>(s_, pes_fn_14052C440, side_, opponent_); }

 private:
  uint64_t Side() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), At<uint32_t>(side_ + kSideIndex)); }
  float InnerWidth() const { return At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchInnerWidth); }
  PesState& s_;
  const uint64_t side_, orders_, team_, match_, body_;
  const uint32_t opponent_, man_, k_;
  const bool urgent_;
};

void MayMark(PesState& s) {
  const uint64_t side = s.gpr[RDX], orders = s.gpr[R8];
  const uint32_t opponent = uint32_t(s.gpr[R9]), man = uint32_t(s.rd(s.gpr[RSP] + 0x28, 4));
  const bool lone = uint8_t(s.rd(s.gpr[RSP] + 0x38, 1)) != 0, urgent = uint8_t(s.rd(s.gpr[RSP] + 0x40, 1)) != 0;
  s.gpr[RSP] -= kBelow;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(side + kSideIndex));
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint32_t restart = At<int32_t>(match + kMatchPlay) != 1 ? At<uint32_t>(match + kMatchRestart) : 0;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), opponent);
  if (!lone && !urgent && restart - 2 > 3) {
    // Three calls whose answers PES throws away.
    CallFromPesFrame(s, pes_fn_141E5D4C0, At<uint64_t>(side + kSideRandom), 188);
    CallFromPesFrame(s, pes_fn_141E532D0);
    CallFromPesFrame(s, pes_fn_140A48A10, Main(), opponent);
  }
  Match asked(s, side, orders, team, match, body, opponent, man, urgent);
  const bool may = pes::mark_may::MayMark(asked);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(140527E10, MayMark, 1)
