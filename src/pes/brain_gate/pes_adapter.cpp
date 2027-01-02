// The brain's gate where PES asks it: (what the brain holds, whether to report) -> he thinks.
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "gate.hpp"

#define PES_FUNCTIONS(X) X(14063C560) X(140A48910) X(140A48A30) X(140A627E0) X(140A6E340) X(140A3E190) X(140A85E10) X(1405CE4E0) X(140A3C8F0) \
  X(140A55D40) X(14062AEC0) X(140A6E5E0) X(140A57800) X(140A6E3F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::shape::AddressOf;
using pes::shape::Main;
using namespace pes::brain_gate;

enum { RAX = 0, RCX = 1, RDX = 2 };

constexpr uint64_t kMainBall = 0x40, kMainCursors = 0x180, kMainMatch = 0x270, kMainPitch = 0x2AA8;
constexpr uint64_t kHeWho = 0x04, kHeLeave = 0x14, kHeAi = 0x38, kAiAnalysis = 0x18, kAiEvents = 0xE0;
constexpr uint64_t kOnPitch = 0x1748, kPhase = 0x1168, kPlay = 0x116C, kStoppage = 0x1554, kFlag = 0x11B2, kTaker = 0x173C, kSetState = 0x11D4,
                   kSetMan = 0x11C8;
constexpr uint64_t kCursorBytes = 0x74, kCursorFlag = 0x0D, kCursorMan = 0x20, kCursors = 24;
constexpr uint64_t kTeamBars = 0x6A4, kTeamRoles = 0x4C00, kTeamManForTheBall = 0x78, kAnalysisBall = 0x2482C, kAnalysisSideFlags = 0x251FA;
constexpr uint64_t kReportName = 0x142BEEA20;

struct Who {
  uint32_t player;
  int32_t number, side, unknown;
};

class PesMatch : public Match {
 public:
  PesMatch(PesState& s, uint64_t he, const Who& who)
      : s_(s), he_(he), who_(who), ai_(At<uint64_t>(he + kHeAi)), match_(At<uint64_t>(Main() + kMainMatch)),
        pitch_(At<uint64_t>(Main() + kMainPitch)), motion_(Call<uint64_t>(s, pes_fn_140A48910, Main(), who.player)),
        team_(Call<uint64_t>(s, pes_fn_140A48A30, Main(), uint32_t(who.side))), carrier_(Call<uint32_t>(s, pes_fn_140A627E0, ai_, 0)) {}

  bool IsOnThePitch() override { return (uint32_t(who_.player) <= 21 && At<uint8_t>(match_ + kOnPitch + who_.player) != 0); }
  bool IsHeldWithoutLeave() override {
    const uint64_t cursors = At<uint64_t>(Main() + kMainCursors);
    for (uint64_t k = 0; k < kCursors; ++k) {
      const uint64_t record = cursors + k * kCursorBytes;
      if (At<uint32_t>(record + kCursorMan) != who_.player) continue;
      return At<uint8_t>(record + kCursorFlag) == 0 && At<uint8_t>(he_ + kHeLeave) == 0;
    }
    return false;
  }
  int Phase() override { return At<int32_t>(match_ + kPhase); }
  int Play() override { return At<int32_t>(match_ + kPlay); }
  int Stoppage() override { return At<int32_t>(match_ + kStoppage); }
  bool TeamBars() override { return At<int32_t>(team_ + kTeamBars + 4 * int64_t(who_.number)) != 0; }
  bool IsLateInAKick() override {
    return Call<bool>(s_, pes_fn_140A6E340, Motion()) && At<uint16_t>(motion_ + 0x1A) > At<uint16_t>(motion_ + 0x1C);
  }
  bool EventLetsPlay() override { return At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(ai_ + kAiEvents), 0) + 0x2D) != 0; }
  void Report(int play) override {
    const uint64_t what = Call<uint64_t>(s_, pes_fn_140A85E10, play);
    Call(s_, pes_fn_1405CE4E0, who_.player, kReportName, what);
  }
  bool MatchFlag() override { return At<uint8_t>(match_ + kFlag) != 0; }
  bool IsCalledForStoppage() override { return Call<bool>(s_, pes_fn_140A3C8F0, match_, who_.player); }
  uint32_t NamedTaker() override { return At<uint32_t>(match_ + kTaker); }
  int SetPieceState() override { return At<int32_t>(match_ + kSetState); }
  uint32_t SetPieceMan() override { return At<uint32_t>(match_ + kSetMan); }
  bool SideIsUsers() override { return Call<bool>(s_, pes_fn_140A55D40, At<uint64_t>(Main() + kMainCursors), uint32_t(who_.side), 1); }
  bool UserLetsHim() override { return Call<bool>(s_, pes_fn_14062AEC0, At<uint64_t>(Main() + kMainCursors), who_.player); }
  uint32_t Carrier() override { return carrier_; }
  bool MotionReceives() override { return Call<bool>(s_, pes_fn_140A6E5E0, Motion()); }
  uint32_t TeamsManForTheBall() override { return At<uint32_t>(team_ + kTeamManForTheBall); }
  int Role() override { return At<int32_t>(team_ + kTeamRoles + 4 * int64_t(who_.number < int(kTeamSize) ? who_.number : 0)); }
  bool MotionHoldsKeeper() override {
    return (At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A48910, Main(), who_.player) + 8) >> 5 & 1) != 0;
  }
  bool AnalysisFlagsHisSide() override { return At<uint8_t>(Analysis() + kAnalysisSideFlags + (who_.side < 2 ? int64_t(who_.side) : 0)) != 0; }
  float BallWord() override { return At<float>(Call<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)) + 4); }
  float BallAcross() override { return At<float>(Analysis() + kAnalysisBall + 8); }
  float BallUp() override { return At<float>(Analysis() + kAnalysisBall) * float(At<int8_t>(team_ + pes::defence::kTeamForward)); }
  float PitchBoxLine() override { return At<float>(pitch_ + 0x18); }
  float PitchBoxHalfWidth() override { return At<float>(pitch_ + 0x1C); }
  bool MotionWakesKeeper() override { return Call<bool>(s_, pes_fn_140A6E3F0, Motion()) || Motion() == 0x44; }

 private:
  int Motion() const { return At<int8_t>(motion_ + 1); }
  uint64_t Analysis() const { return At<uint64_t>(ai_ + kAiAnalysis); }

  PesState& s_;
  const uint64_t he_;
  const Who who_;
  const uint64_t ai_, match_, pitch_, motion_, team_;
  const uint32_t carrier_;
};

void BrainGate(PesState& s) {
  const pes::StackRoom room(s, 0x108);
  const uint64_t he = s.gpr[RCX];
  const bool report = uint8_t(s.gpr[RDX]) != 0;
  Who who{};
  Call(s, pes_fn_14063C560, AddressOf(who), At<uint64_t>(he + kHeAi), At<uint32_t>(he + kHeWho));
  PesMatch m(s, he, who);
  s.gpr[RAX] = Thinks(m, who.player, report, Numbers{});
}

}  // namespace

PES_REPLACE_ANSWERS(14210E200, BrainGate, 1)
