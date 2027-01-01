// Between PES's match and lanes.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../carrier_memory.hpp"
#include "lanes.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(141E532D0) X(140599D90) X(140A4C720) X(140A92D40) X(14043A0A0) X(140A71560) X(140A7B2C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::spot_measure::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisBall = 0x2482C, kAnalysisMarks = 0x25378;
constexpr uint64_t kMotionPosition = 0x55C, kMotionVelocity = 0x574, kTeamHeading = 0x250, kTeamForward = 0x254;
constexpr uint64_t kFrame = 0xB8, kScratchA = 0x20, kScratchB = 0x30;

class PesMatch final : public pes::spot_measure::LaneMatch {
 public:
  PesMatch(PesState& s, uint64_t teams, uint32_t man) : s_(s), teams_(teams), man_(man) {}

  float SideHeading(int side) override { return At<float>(Team(side) + kTeamHeading); }
  const Vec3& Place() override { return At<Vec3>(Motion() + kMotionPosition); }
  Vec3 Velocity() override { return At<Vec3>(Motion() + kMotionVelocity); }
  float TicksPerSecond() override { return Ask<float>(pes_fn_141E532D0); }
  float OtherLine(int side) override { return Ask<float>(pes_fn_140599D90, teams_, side); }
  int8_t Forward(int side) override { return At<int8_t>(Team(side) + kTeamForward); }
  bool Past(float a, float b, uint8_t forward, float slack) override { return Ask<bool>(pes_fn_140A4C720, a, b, forward, slack); }
  float Atan2(float x, float z) override { return Ask<float>(pes_fn_140A92D40, x, z); }
  float AngleBetween(float a, float b) override { return Ask<float>(pes_fn_14043A0A0, a, b); }
  const Vec3& Ball() override { return At<Vec3>(At<uint64_t>(teams_ + kTeamsAnalysis) + kAnalysisBall); }
  uint8_t LaneOf(const Vec3& at) override {
    // PES hands over copies in its frame.
    const uint64_t copy = s_.gpr[RSP] + (second_ ? kScratchB : kScratchA);
    second_ = true;
    At<Vec3>(copy) = at;
    const float half_width = At<float>(At<uint64_t>(Main() + pes::carrier::kMainField) + 4);
    return Ask<uint8_t>(pes_fn_140A71560, half_width, copy);
  }
  uint8_t Mark(int side, uint8_t lane) override {
    return At<uint8_t>(Ask<uint64_t>(pes_fn_140A7B2C0, At<uint64_t>(teams_ + kTeamsAnalysis) + kAnalysisMarks, side, lane));
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(pes::carrier::kMatchMain); }
  uint64_t Team(int side) { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side); }
  uint64_t Motion() { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man_); }

  PesState& s_;
  uint64_t teams_;
  uint32_t man_;
  bool second_ = false;
};

// (teams, the side whose heading counts, man, spot) -> al
void WayAcrossHolds(PesState& s) {
  const uint64_t teams = s.gpr[RCX], side_at = s.gpr[RDX], spot = s.gpr[R9];
  const uint32_t man = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, teams, man);
  const bool holds = pes::spot_measure::WayAcrossHolds(match, pes::spot_measure::kStockLanes, At<int32_t>(side_at), man, At<Vec3>(spot));
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = holds;
}

}  // namespace

PES_REPLACE_ANSWERS(140670E20, WayAcrossHolds, 1)
