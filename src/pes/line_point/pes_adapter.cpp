// Between PES's match and point.hpp. 0x14059B180 is (out, the match's AI, man) -> out.
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "point.hpp"

#define PES_FUNCTIONS(X) X(141E532D0) X(1405A09E0) X(1405A9820) X(140A71260) X(140A8F7C0) X(140A54560)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::line_point::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kRunKinds = 0xA2A0, kChannel = 0x290, kChannelSide = 0x2A4, kOrderStride = 0x40;
constexpr uint64_t kFieldHalfWidth = 0x04, kFieldGoalAreaHalfWidth = 0x14;
constexpr uint64_t kFrame = 0x100, kHeadingAt = 0x40, kPointAt = 0x50, kFromAt = 0x60;

class Asked : public pes::line_point::Match {
 public:
  Asked(PesState& s, uint64_t teams, uint32_t man)
      : s_(s), teams_(teams), side_(man >= pes::line_point::kTeamSize && man < pes::line_point::kPlayers),
        analysis_(At<uint64_t>(teams + pes::touch::kTeamsAnalysis)) {}

  float FpsAsFloat() override { return Ask<float>(pes_fn_141E532D0); }
  Vec3 Position(uint32_t player) override { return pes::touch::MotionOf(s_, player).at; }
  Vec3 MovePerTick(uint32_t player) override { return pes::touch::MotionOf(s_, player).moves; }
  Vec3 Ball() override { return At<Vec3>(analysis_ + pes::touch::kAnalysisBall); }
  float OffsideLine(int side) override {
    return At<float>(analysis_ + pes::defence::kAnalysisOffsideLines + pes::defence::kOffsideLineBytes * uint64_t(side) + 4);
  }
  int RunKind(uint32_t number) override { return At<int32_t>(Team() + kRunKinds + 4 * number); }
  int32_t ChannelOf(uint32_t number) override { return At<int32_t>(Team() + kChannel + kOrderStride * number); }
  float ChannelSide(uint32_t number) override { return At<float>(Team() + kChannelSide + kOrderStride * number); }
  bool MayStepOff(uint32_t player) override { return Ask<bool>(pes_fn_1405A09E0, teams_, player); }
  bool MayNotStepOff(uint32_t player) override { return Ask<bool>(pes_fn_1405A9820, teams_, player); }
  float BearingOfLineWith(uint32_t player) override {
    const uint8_t forward = At<uint8_t>(Team() + pes::touch::kTeamForward);
    return At<float>(Ask<uint64_t>(pes_fn_140A71260, analysis_, forward) + 4 * uint64_t(player));
  }
  void Step(Vec3& point, float heading, float length_m) override {
    At<float>(Slot(kHeadingAt)) = heading;
    Ask<void>(pes_fn_140A8F7C0, pes::touch::AddressOf(point), Slot(kHeadingAt), length_m);
  }
  float HalfWidth() override { return At<float>(Field() + kFieldHalfWidth); }
  float GoalAreaHalfWidth() override { return At<float>(Field() + kFieldGoalAreaHalfWidth); }
  void KeepOnThePitch(Vec3& point, const Vec3& from) override {
    At<Vec3>(Slot(kFromAt)) = from;
    Ask<void>(pes_fn_140A54560, Field(), pes::touch::AddressOf(point), Slot(kFromAt), 0.0f, 0.0f);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Slot(uint64_t at) const { return s_.gpr[RSP] + at; }
  uint64_t Team() { return pes::touch::TeamOf(s_, side_); }
  static uint64_t Field() { return At<uint64_t>(pes::touch::Main() + pes::touch::kMainField); }

  PesState& s_;
  const uint64_t teams_;
  const int side_;
  const uint64_t analysis_;
};

void Run(PesState& s) {
  const uint64_t out = s.gpr[RCX], teams = s.gpr[RDX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, teams, man);
  pes::line_point::PointOnTheLine(match, At<Vec3>(out), man);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14059B180, Run, 8, {s.gpr[RCX], 12})
