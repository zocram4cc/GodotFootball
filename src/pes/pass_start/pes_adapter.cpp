// Between PES's match and rule.hpp: (_, record, to, from, delay, wait, byte, the teams)
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A10) X(140A48910) X(140A48A30) X(140A627E0) X(140A53F90) X(140A57710) X(141E532E0) X(141E532D0) X(140A6C990)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::pass_start::Spot;

enum { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x78;
constexpr uint64_t kTeamNext = 0x78, kTeamFlag = 0x255, kTeamsAnalysis = 0x18, kAnalysisBallOwner = 0x24838, kAnalysisBall = 0x2482C;
constexpr uint64_t kMotionFacing = 0x554, kMotionAt = 0x55C, kMotionVelocity = 0x574, kActionKind = 0x40, kActionCourse = 0x124;

class Man {
 public:
  Man(PesState& s, uint64_t teams, uint32_t from, uint32_t to) : s_(s), entry_(s.gpr[RSP]), teams_(teams), from_(from), to_(to) {}

  void Look() {
    motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), from_);
    action_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), from_);
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), Side(from_));
  }
  bool HasTheBall() { return from_ == CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, teams_, 0); }
  bool IsTheBallAheadOfHim() {
    const uint64_t word = entry_ + 0x30;  // PES uses the slot of `wait`, which this way does not need
    s_.wr(word, 255, 4);
    return CallFromPesFrame<bool>(s_, pes_fn_140A53F90, teams_, word);
  }
  bool IsNext() const { return from_ == At<uint32_t>(team_ + kTeamNext); }
  bool TeamFlag() const { return At<uint8_t>(team_ + kTeamFlag) != 0; }
  bool AMateOfTheReceiverHasTheBall() const {
    const uint32_t owner = At<uint32_t>(Analysis() + kAnalysisBallOwner);
    return owner <= 21 && Side(owner) == Side(to_);
  }
  Spot BallOfTheAnalysis() const { return At<Spot>(Analysis() + kAnalysisBall); }
  uint32_t TicksPerSecond() { return CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0); }
  Spot AheadOfHim(uint32_t ticks) const {
    const float t = float(ticks);
    const Spot& at = At<Spot>(motion_ + kMotionAt);
    const Spot& v = At<Spot>(motion_ + kMotionVelocity);
    return {t * v.x + at.x, t * v.y + at.y, t * v.z + at.z};
  }
  Spot Place() const { return At<Spot>(motion_ + kMotionAt); }
  bool HasAMotion() const { return motion_ != 0; }
  bool ActionIsTurning() const { return At<uint8_t>(action_ + kActionKind) == 1; }  // INF
  bool ActionGoesAsFaced() const { return (uint8_t(At<uint8_t>(action_ + kActionKind) - 1) & 251) == 0; }
  float ActionCourse() const { return At<float>(action_ + kActionCourse); }
  float Facing() const { return At<float>(motion_ + kMotionFacing); }
  float BallBearing() { return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57710, At<uint64_t>(Main() + kMainBall))); }
  float FramesASecond() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  Spot Velocity(float moving_mps) {
    const float a_frame = moving_mps / FramesASecond();
    float room[4];
    return At<Spot>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6C990, motion_, AddressOf(room), a_frame));
  }

 private:
  static uint32_t Side(uint32_t man) { return int32_t(man) >= kTeamSize && int32_t(man) < kPlayers; }
  uint64_t Analysis() const { return At<uint64_t>(teams_ + kTeamsAnalysis); }

  PesState& s_;
  const uint64_t entry_, teams_;
  const uint32_t from_, to_;
  uint64_t motion_ = 0, action_ = 0, team_ = 0;
};

void WhereThePassStarts(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  pes::pass_start::Start& start = At<pes::pass_start::Start>(s.gpr[RDX]);
  const uint32_t to = uint32_t(s.gpr[R8]), from = uint32_t(s.gpr[R9]);
  const float delay = At<float>(entry + 0x28), wait = At<float>(entry + 0x30);
  const uint8_t handed_in = At<uint8_t>(entry + 0x38);
  Man he(s, At<uint64_t>(entry + 0x40), from, to);
  start.from = from;
  start.to = to;
  s.gpr[RSP] = entry - kFrame;
  he.Look();
  pes::pass_start::Fill(he, {}, start, delay, wait, handed_in);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(1405B94F0, WhereThePassStarts, {s.gpr[RDX], 0x3E})
