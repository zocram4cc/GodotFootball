// Between PES's match and rule.hpp: (the teams, player, a spot he would run to) -> yes or no
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X)                                                                                                    \
  X(140A627E0) X(140A48A30) X(140A3E190) X(140A48A10) X(140A57800) X(1405969B0) X(140A76240) X(140A92D40) X(140A8F7C0) \
  X(140A90D30) X(140655660) X(141E532D0) X(140A6CF70) X(140A57720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::cut_it_out::Spot;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0xE8;
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsScene = 0xE0, kAnalysisBall = 0x2482C, kTeamWords = 0xB748;
constexpr uint64_t kMotionAt = 0x55C, kMotionAiming = 0x5D0;

class Man {
 public:
  Man(PesState& s, uint64_t teams, uint32_t me, uint64_t spot)
      : s_(s), teams_(teams), me_(me), side_(int32_t(me) >= kTeamSize && int32_t(me) < kPlayers), spot_(spot) {}

  bool SomebodyHasTheBall() { return CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, teams_, 0) <= 21; }
  uint32_t TeamsWordForHim() {
    const uint32_t number = me_ <= 21 ? me_ % kTeamSize : 0;
    return At<uint32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kTeamWords + uint64_t(number) * 4);
  }
  int SceneKind() {
    return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsScene), 0));
  }
  void LookAtTheBall() {
    mine_ = Motion(me_);
    ball_ = At<uint64_t>(Main() + kMainBall);
    at_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, ball_);
  }
  const Spot& Ball() const { return At<Spot>(at_); }
  Spot BallOfTheAnalysis() const { return At<Spot>(At<uint64_t>(teams_ + kTeamsAnalysis) + kAnalysisBall); }
  uint32_t Taker() { return CallFromPesFrame<uint32_t>(s_, pes_fn_1405969B0, teams_, side_); }
  int MotionAim(uint32_t taker) { return At<int32_t>(Motion(taker) + kMotionAiming); }
  void HisAim(uint32_t taker, Spot& aim) {
    aim = At<Spot>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A76240, Motion(taker)));
  }
  float Atan2(float x, float z) { return CallFromPesFrame<float>(s_, pes_fn_140A92D40, x, z); }
  void Move(Spot& spot, const float& bearing, float metres) {
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(spot), AddressOf(bearing), metres);
  }
  Spot WhereHisWayCrosses(const Spot& ball, const Spot& aim) {
    float met[4] = {};
    CallFromPesFrame(s_, pes_fn_140A90D30, AddressOf(met), mine_ + kMotionAt, spot_, AddressOf(ball), AddressOf(aim));
    return {met[0], met[1], met[2]};
  }
  int FramesToGetTo(const Spot& spot) {
    return CallFromPesFrame<int>(s_, pes_fn_140655660, teams_, me_, AddressOf(spot), 0, uint8_t(0));
  }
  float FramesASecond() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  Spot BallIn(uint32_t frames) { return At<Spot>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_, frames)); }
  const Spot& BallVelocity() { return At<Spot>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57720, ball_)); }

 private:
  uint64_t Motion(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t me_, side_;
  const uint64_t spot_;
  uint64_t mine_ = 0, ball_ = 0, at_ = 0;
};

void CanHeCutItOut(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]), s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::cut_it_out::CanHe(he, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140674F00, CanHeCutItOut, 1)
