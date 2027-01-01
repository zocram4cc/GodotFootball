// Between PES's referee and rule.hpp: (the judge) -> yes or no
#include <cstddef>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X)                                                                                              \
  X(14050CD70) X(140A489D0) X(140A3AF90) X(140A73E20) X(140A48A30) X(1405103E0) X(140A3E190) X(14050F580) X(140A48910) \
  X(140A6E0F0) X(140A60530) X(140A48A10) X(140A57800) X(140A6CBD0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::advantage_on::Spot;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0xC8;
constexpr uint64_t kJudgeWaited = 0x10, kJudgeOffender = 0x14, kJudgeMan = 0x18, kJudgeKind = 0x28, kJudgeOver = 0x48,
                   kJudgeForgotten = 0xA8, kJudgeReferee = 0x3B8;
constexpr uint64_t kTeamList = 3144 + 0x3FB8, kTeamsAnalysis = 0x18, kTeamsScene = 0xE0, kAnalysisBall = 0x2482C;
constexpr uint64_t kSceneSide = 0x04, kSceneSpot = 0x50, kMotionAt = 0x55C, kActionMotion = 0x01;

class Judge {
 public:
  Judge(PesState& s, uint64_t judge) : s_(s), judge_(judge) {}

  uint32_t Clock() { return uint16_t(CallFromPesFrame<uint32_t>(s_, pes_fn_14050CD70, judge_)); }
  uint32_t Waited() const { return At<uint32_t>(judge_ + kJudgeWaited); }
  int Kind() const { return At<int32_t>(judge_ + kJudgeKind); }
  bool IsOver() const { return At<uint8_t>(judge_ + kJudgeOver) != 0; }
  int CardOfTheMan() {
    const uint64_t side = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), OffendersSide() ^ 1u);
    const uint64_t his = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3AF90, side, At<uint32_t>(judge_ + kJudgeMan));
    return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A73E20, his));
  }
  bool OtherTeamHasHimListed() {
    const uint32_t man = At<uint32_t>(judge_ + kJudgeMan);
    const uint32_t number = man <= 21 ? man % kTeamSize : 0;
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), OffendersSide() ^ 1u);
    return At<uint32_t>(team + kTeamList + uint64_t(number) * 4) != 0;
  }
  bool MayStillPlayOn() { return CallFromPesFrame<bool>(s_, pes_fn_1405103E0, judge_, 0); }
  void LookAtTheScene() {
    referee_ = At<uint64_t>(judge_ + kJudgeReferee);
    scene_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(At<uint64_t>(referee_) + kTeamsScene), 0);
  }
  uint32_t OffendersSide() const {
    const int32_t man = At<int32_t>(judge_ + kJudgeOffender);
    return man >= kTeamSize && man < kPlayers;
  }
  uint32_t NearestOfSide(uint32_t side) {
    return CallFromPesFrame<uint32_t>(s_, pes_fn_14050F580, At<uint64_t>(judge_ + kJudgeReferee), side, 0);
  }
  int ActionOf(uint32_t man) {
    return At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), man) + kActionMotion);
  }
  bool IsOutOfIt(int action) { return CallFromPesFrame<bool>(s_, pes_fn_140A6E0F0, int32_t(int8_t(action))); }
  int SceneKind() const { return At<int32_t>(scene_); }
  bool SceneIsRunning() { return CallFromPesFrame<uint8_t>(s_, pes_fn_140A60530, scene_ + kSceneSide) != 0; }
  uint32_t SceneSide() const { return At<uint32_t>(scene_ + kSceneSide); }
  void Forget() {
    const uint64_t at = judge_ + kJudgeForgotten;
    At<uint8_t>(at) = 0;
    At<uint32_t>(at + 0x04) = 255;
    At<uint32_t>(at + 0x08) = 255;
    At<uint32_t>(at + 0x0C) = 24;
    At<uint64_t>(at + 0x10) = 24;
    At<uint32_t>(at + 0x18) = 0;
  }
  Spot Place(uint32_t man) { return At<Spot>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man) + kMotionAt); }
  Spot RealBall() { return At<Spot>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall))); }
  Spot RestartSpot(const Spot& ball) {
    Spot spot = ball;
    CallFromPesFrame(s_, pes_fn_140A6CBD0, scene_ + kSceneSpot, AddressOf(spot));
    return spot;
  }
  Spot BallOfTheAnalysis() const { return At<Spot>(At<uint64_t>(At<uint64_t>(referee_) + kTeamsAnalysis) + kAnalysisBall); }

 private:
  PesState& s_;
  const uint64_t judge_;
  uint64_t referee_ = 0, scene_ = 0;
};

void DoesPlayGoOn(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Judge he(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::advantage_on::IsOn(he, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(14050FF50, DoesPlayGoOn, 1, {s.gpr[RCX] + kJudgeForgotten, 0x1C})
