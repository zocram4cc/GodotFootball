// Between PES's match and rule.hpp: (the cross's context, player, the four listed) -> how
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140618E40) X(14061B660)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::cross_run_how::Spot;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x98;
constexpr uint64_t kContextSide = 0x18, kTeamsAnalysis = 0x18, kAnalysisBallZ = 0x24834, kPlayOnPitch = 0x1748, kMotionAt = 0x55C;
constexpr uint64_t kTeamWords = 0xA2A0, kTeamPlans = 0x288, kPlanBytes = 64;

class Man {
 public:
  Man(PesState& s, uint64_t context, uint32_t me, uint64_t listed) : s_(s), context_(context), me_(me), listed_(listed) {}

  uint32_t Me() const { return me_; }
  int PlannedRun(uint32_t set_role) {
    const uint32_t number = me_ <= 21 ? me_ % kTeamSize : 0;
    const uint64_t team = Team();
    if (number >= kTeamSize || At<uint32_t>(team + kTeamWords + uint64_t(number) * 4) != set_role) return -1;
    const uint8_t planned = At<uint8_t>(Team() + kTeamPlans + uint64_t(number) * kPlanBytes);
    return (planned & 253) == 0 ? planned : -1;
  }
  const Spot& MyPlace() {
    if (mine_ == 0) {
      analysis_ = At<uint64_t>(At<uint64_t>(context_) + kTeamsAnalysis);
      mine_ = Motion(me_) + kMotionAt;
    }
    return At<Spot>(mine_);
  }
  float BallZ() const { return At<float>(analysis_ + kAnalysisBallZ); }
  void Reconsider(int& how) {
    int32_t word = how;
    CallFromPesFrame(s_, pes_fn_140618E40, context_, me_, AddressOf(word));
    word_ = word;
    how = word;
  }
  bool IsForcedFar() { return CallFromPesFrame<uint8_t>(s_, pes_fn_14061B660, At<uint64_t>(context_), me_) != 0; }
  float AreaHalfWidth() const { return FieldAt(0x14); }
  uint32_t Listed(int i) const { return At<uint32_t>(listed_ + uint64_t(i) * 4); }
  bool IsPlaying(uint32_t man) const { return At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kPlayOnPitch + man) != 0; }
  const Spot& Place(uint32_t man) { return At<Spot>(Motion(man) + kMotionAt); }

 private:
  uint64_t Team() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), At<uint32_t>(context_ + kContextSide)); }
  uint64_t Motion(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }

  PesState& s_;
  const uint64_t context_;
  const uint32_t me_;
  const uint64_t listed_;
  uint64_t analysis_ = 0, mine_ = 0;
  int32_t word_ = 0;
};

void HowHeRunsIn(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]), s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = uint32_t(pes::cross_run_how::How(he, {}));
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140619000, HowHeRunsIn, 1)
