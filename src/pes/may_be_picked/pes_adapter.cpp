// Between PES's match and may_be_picked.hpp (0x14061AD10).
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "may_be_picked.hpp"

#define PES_FUNCTIONS(X) X(140643A30) X(140A48A10) X(140A76240) X(140439EF0) X(140A4C720) X(14043A0A0) X(140A4C9A0) X(140A4E720) X(141E532D0) \
  X(140458740) X(140A6C6D0) X(1415A1780) X(1404C8DC0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0xB8, kPickAi = 0x00, kPickTeam = 0x08, kPickSide = 0x18, kAiAnalysis = 0x18, kAnalysisBall = 0x2482C;
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamCallWord = 0x288, kTeamCallStride = 64, kFieldBoxHalfWidth = 0x1C;

class Him {
 public:
  Him(PesState& s, uint64_t pick, uint32_t man) : s_(s), pick_(pick), man_(man), ai_(At<uint64_t>(pick + kPickAi)) {}

  bool IsRuledOutByPes() { return CallFromPesFrame<bool>(s_, pes_fn_140643A30, ai_, At<uint32_t>(pick_ + kPickSide), man_); }  // OPEN
  void LooksAtTheBall() {
    at_ = Motion() + kMotionPosition;
    ball_ = At<uint64_t>(ai_ + kAiAnalysis) + kAnalysisBall;
  }
  float X() const { return At<Vec3>(at_).x; }
  float Z() const { return At<Vec3>(at_).z; }
  float BallX() const { return At<Vec3>(ball_).x; }
  float BallZ() const { return At<Vec3>(ball_).z; }
  float AcrossFromBall() const { return std::fabs(Z() - BallZ()); }
  float SquaredToBall() const { return Squared(X() - BallX(), Z() - BallZ()); }
  void LooksAtHisWay() {
    team_ = At<uint64_t>(pick_ + kPickTeam);
    way_ = At<uint8_t>(team_ + kTeamForward);
    const uint64_t target = CallFromPesFrame<uint64_t>(s_, pes_fn_140A76240, Motion());
    his_way_ = CallFromPesFrame<float>(s_, pes_fn_140439EF0, at_, target);
    heading_ = At<float>(At<uint64_t>(pick_ + kPickTeam) + kTeamHeading);
  }
  float SpotLine() const { return FieldAt(kFieldSpotLine); }
  float BoxLine() const { return FieldAt(kFieldBoxLine); }
  float GoalAreaHalfWidth() const { return FieldAt(kFieldGoalAreaHalfWidth); }
  float BoxHalfWidth() const { return FieldAt(kFieldBoxHalfWidth); }
  float Way() const { return float(int8_t(way_)); }
  bool IsTheBallUpFromHim(float metres) { return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, BallX(), X(), way_, metres); }  // INF
  float DegreesHisTargetIsOffTheAttack() { return Apart(his_way_); }
  bool IsTheBallOnAFlank(float metres) { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, ai_, man_, metres); }  // INF
  bool IsAnOpponentInTheSector(float angle, float metres) {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4E720, ai_, man_, heading_, angle, metres, uint8_t{0}, uint8_t{0}, 0.f);
  }
  float DegreesHeRunsOffTheAttack() {
    const uint64_t motion = Motion();
    const float slowest = pes::may_be_picked::Numbers{}.slowest_mps / CallFromPesFrame<float>(s_, pes_fn_141E532D0);
    return Apart(CallFromPesFrame<float>(s_, pes_fn_140458740, motion, slowest));
  }
  float Speed() {
    const uint64_t motion = Motion();
    const float slowest = pes::may_be_picked::Numbers{}.slowest_mps / CallFromPesFrame<float>(s_, pes_fn_141E532D0);
    Vec3 room;
    const Vec3& v = At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6C6D0, motion, AddressOf(room), slowest));
    return CallFromPesFrame<float>(s_, pes_fn_1415A1780, v.z * v.z + v.x * v.x);
  }
  float AsSpeed(float value) { return CallFromPesFrame<float>(s_, pes_fn_1404C8DC0, value); }
  int Word() const {
    const uint32_t nth = man_ <= 21 ? man_ % kTeamSize : 0;
    return At<uint8_t>(At<uint64_t>(pick_ + kPickTeam) + nth * kTeamCallStride + kTeamCallWord);
  }

 private:
  uint64_t Motion() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_); }
  float Apart(float bearing) { return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, heading_, bearing)); }

  PesState& s_;
  const uint64_t pick_;
  const uint32_t man_;
  const uint64_t ai_;
  uint64_t at_ = 0, ball_ = 0, team_ = 0;
  float his_way_ = 0, heading_ = 0;
  uint8_t way_ = 0;
};

// (the pick: computer's team, team, -, side; a man)
void MayHeBePicked(PesState& s) {
  const uint64_t pick = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  Him he(s, pick, man);
  const bool may = pes::may_be_picked::May(he, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(14061AD10, MayHeBePicked, 1)
