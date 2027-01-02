// Between PES's match and measure.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "measure.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A92D40) X(140599FF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::spot_measure::Measure;
using pes::spot_measure::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisBall = 0x2482C, kMotionPosition = 0x55C;
constexpr uint64_t kFrame = 0x58, kScratchPoint = 0x20;

class PesMatch final : public pes::spot_measure::Match {
 public:
  PesMatch(PesState& s, uint64_t teams, uint32_t man, uint64_t spot) : s_(s), teams_(teams), man_(man), spot_(spot) {}

  // Asked once, before the first bearing.
  const Vec3& Place() override {
    return At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, At<uint64_t>(pes::carrier::kMatchMain), man_) + kMotionPosition);
  }
  const Vec3& Ball() override { return At<Vec3>(At<uint64_t>(teams_ + kTeamsAnalysis) + kAnalysisBall); }
  Vec3 Point599FF0() override {
    const uint64_t out = s_.gpr[RSP] + kScratchPoint;
    CallFromPesFrame(s_, pes_fn_140599FF0, out, teams_, man_, spot_);
    return At<Vec3>(out);
  }
  float Atan2(float x, float z) override { return CallFromPesFrame<float>(s_, pes_fn_140A92D40, x, z); }

 private:
  PesState& s_;
  uint64_t teams_;
  uint32_t man_;
  uint64_t spot_;
};

// (out, teams, man, spot, value) -> out
void MeasureSpot(PesState& s) {
  const uint64_t out = s.gpr[RCX], teams = s.gpr[RDX], spot = s.gpr[R9];
  const uint32_t man = uint32_t(s.gpr[R8]);
  const float value = At<float>(s.gpr[RSP] + 0x28);
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, teams, man, spot);
  pes::spot_measure::MeasureSpot(match, man, At<Vec3>(spot), value, At<Measure>(out));
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140591B70, MeasureSpot, 8, {s.gpr[RCX], sizeof(Measure)})
