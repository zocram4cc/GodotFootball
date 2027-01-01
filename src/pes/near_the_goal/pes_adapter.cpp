// Between PES's match and near_the_goal.hpp (0x140632210).
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "near_the_goal.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(14062ACF0) X(1415A1780)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x38, kPickAi = 0x00, kPickSide = 0x10, kAiAnalysis = 0x18, kAnalysisBall = 0x2482C, kTeamForward = 0x254;
constexpr uint64_t kAnalysisRanking = 0x24710, kRankOfMan = 0xAE;

class Him {
 public:
  Him(PesState& s, uint64_t pick, uint64_t nth) : s_(s), pick_(pick), nth_(nth), analysis_(At<uint64_t>(At<uint64_t>(pick) + kAiAnalysis)) {
    way_ = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(pick + kPickSide)) + kTeamForward);
  }
  float LineForTheBall() { return CallFromPesFrame<float>(s_, pes_fn_14062ACF0, At<uint64_t>(pick_ + kPickAi), At<uint32_t>(pick_ + kPickSide)); }  // INF
  float BallUp() const { return float(int8_t(way_)) * At<float>(analysis_ + kAnalysisBall); }
  float FromTheGoal() {
    const uint32_t man = At<uint32_t>(pick_ + kPickSide) * kTeamSize + At<uint32_t>(nth_);
    CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man);
    const uint64_t analysis = At<uint64_t>(At<uint64_t>(pick_ + kPickAi) + kAiAnalysis);
    float squared = 0;
    if (man <= 21) {
      const uint64_t rank = At<uint8_t>(analysis + kAnalysisRanking + kRankOfMan + man) + (int32_t(man) < kTeamSize ? 0 : kTeamSize);
      squared = At<float>(analysis + kAnalysisRanking + rank * 8);
    }
    return CallFromPesFrame<float>(s_, pes_fn_1415A1780, squared);
  }

 private:
  PesState& s_;
  const uint64_t pick_, nth_, analysis_;
  uint8_t way_;
};

// (the pick: computer's team, -, -, side; a man's number in the side, strictly)
void IsHeNearTheGoal(PesState& s) {
  const uint64_t pick = s.gpr[RCX], nth = s.gpr[RDX], entry = s.gpr[RSP];
  const bool strictly = uint8_t(s.gpr[R8]) != 0;
  s.gpr[RSP] = entry - kFrame;
  Him he(s, pick, nth);
  const bool is = pes::near_the_goal::Is(he, strictly, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = is;
}

}  // namespace

PES_REPLACE_ANSWERS(140632210, IsHeNearTheGoal, 1)
