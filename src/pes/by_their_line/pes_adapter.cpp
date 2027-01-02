// Between PES's match and line.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "line.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A4F1E0) X(140A4C720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::by_their_line::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisBall = 0x2482C, kAnalysisLine = 0x44, kAnalysisSideBytes = 20;
constexpr uint64_t kMotionPosition = 0x55C, kTeamForward = 0x254;
constexpr uint64_t kFrame = 0x38;

class PesMatch final : public pes::by_their_line::Match {
 public:
  // PES asks for his motion and then his side's team, and keeps both.
  PesMatch(PesState& s, uint64_t teams, int32_t man)
      : s_(s), analysis_(At<uint64_t>(teams + kTeamsAnalysis)), side_(man >= 11 && man < 22 ? 1 : 0),
        motion_(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(pes::carrier::kMatchMain), man)),
        forward_(At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(pes::carrier::kMatchMain), side_) + kTeamForward)) {}

  int AreaOfHim() override { return CallFromPesFrame<int32_t>(s_, pes_fn_140A4F1E0, motion_ + kMotionPosition, forward_); }
  float TheirLine() override {
    const int other = side_ < 2 ? side_ ^ 1 : 0;
    return At<float>(analysis_ + kAnalysisLine + other * kAnalysisSideBytes);
  }
  const Vec3& Place() override { return At<Vec3>(motion_ + kMotionPosition); }
  const Vec3& Ball() override { return At<Vec3>(analysis_ + kAnalysisBall); }
  bool Past(float a, float b, float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, a, b, forward_, slack); }

 private:
  PesState& s_;
  uint64_t analysis_;
  int side_;
  uint64_t motion_;
  uint8_t forward_;
};

// (teams, man) -> al
void UpWithTheirLine(PesState& s) {
  const uint64_t teams = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, teams, man);
  const bool up = pes::by_their_line::UpWithTheirLine(match, pes::by_their_line::kStock);
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = up;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A5EB0, UpWithTheirLine, 1)
