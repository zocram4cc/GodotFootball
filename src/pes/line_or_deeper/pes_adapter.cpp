// Between PES's match and rule.hpp: (the teams .. the side at +0x10) -> x of the line
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140A71500(PesState& s);
void pes_fn_141E532D0(PesState& s);
void pes_fn_140A48A10(PesState& s);

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x38;
constexpr uint64_t kWhoSide = 0x10, kTeamEnd = 0x254, kTeamsAnalysis = 0x18;
constexpr uint64_t kAnalysisLines = 0x44, kAnalysisLineBytes = 20;  // a float for each side
constexpr uint64_t kSideBytes = 88, kSideFirst = 8;                 // of what 0x140A71500 gives
constexpr uint64_t kMotionAt = 0x55C, kMotionVelocity = 0x574;

class Side {
 public:
  Side(PesState& s, uint64_t who) : s_(s), who_(who) {}

  uint32_t DeepestMan() {
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), At<uint32_t>(who_ + kWhoSide));
    const int32_t side = At<int32_t>(who_ + kWhoSide);
    end_ = At<int8_t>(team + kTeamEnd);
    uint64_t list = CallFromPesFrame<uint64_t>(s_, pes_fn_140A71500, Analysis(), uint32_t(uint8_t(end_)));
    if (side < 2) list += uint64_t(int64_t(side) * int64_t(kSideBytes)) + kSideFirst;
    return At<uint32_t>(list);
  }
  float Line() const { return At<float>(Analysis() + uint64_t(int64_t(At<int32_t>(who_ + kWhoSide)) * int64_t(kAnalysisLineBytes)) + kAnalysisLines); }
  float XAhead(uint32_t man, float seconds) {
    const uint64_t frames = uint64_t(int64_t(CallFromPesFrame<float>(s_, pes_fn_141E532D0) * seconds + 0.5f));
    const uint64_t motion = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man);
    return float(int64_t(frames)) * At<float>(motion + kMotionVelocity) + At<float>(motion + kMotionAt);
  }
  int End() const { return end_; }

 private:
  uint64_t Analysis() const { return At<uint64_t>(At<uint64_t>(who_) + kTeamsAnalysis); }

  PesState& s_;
  const uint64_t who_;
  int8_t end_ = 0;
};

void HowDeepTheLineIs(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Side side(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  const float x = pes::line_or_deeper::Depth(side, {});
  s.gpr[RSP] = entry;
  uint32_t bits;
  std::memcpy(&bits, &x, 4);
  s.xmm[0][0] = bits, s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140625A70, HowDeepTheLineIs)
