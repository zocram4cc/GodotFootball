// Between PES's match and before_box.hpp: a test of a man while his side has the ball (0x1405A9950).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "before_box.hpp"

#define PES_FUNCTIONS(X) X(1405969B0) X(140A63680) X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kTeamDirection = 0x254, kTeamClass = 0x4C00, kAnalysisTarget = 0x2482C, kFieldBoxLine = 0x18;

class Man {
 public:
  Man(PesState& s, uint64_t match_ai, uint32_t player)
      : s_(s), match_ai_(match_ai), player_(player), side_(int32_t(player) >= kTeamSize && int32_t(player) < kPlayers) {}

  bool HasASideHolderThatPasses() {
    const uint32_t holder = CallFromPesFrame<uint32_t>(s_, pes_fn_1405969B0, match_ai_, side_);
    return holder <= uint32_t(kPlayers - 1) && CallFromPesFrame<bool>(s_, pes_fn_140A63680, match_ai_, holder);
  }
  float NotedPlaceUpThePitch() {
    const uint64_t analysis = At<uint64_t>(match_ai_ + kTeamsAnalysis);
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
    const uint64_t again = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
    return float(At<int8_t>(again + kTeamDirection)) * At<float>(analysis + kAnalysisTarget);
  }
  float BoxLine() const { return At<float>(At<uint64_t>(Main() + kMainField) + kFieldBoxLine); }
  int SideClass() const {
    const uint64_t nth = player_ <= uint32_t(kPlayers - 1) ? player_ % kTeamSize : 0;
    return At<int32_t>(team_ + kTeamClass + 4 * nth);
  }

 private:
  PesState& s_;
  const uint64_t match_ai_;
  const uint32_t player_;
  const int side_;
  uint64_t team_ = 0;
};

// (the match's AI, the man) -> whether
void Test(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint64_t match_ai = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  Man he(s, match_ai, player);
  const bool holds = pes::target_before_box::Holds(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = holds;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A9950, Test, 1)
