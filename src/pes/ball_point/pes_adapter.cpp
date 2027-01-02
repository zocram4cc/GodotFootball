// Between PES's match and point.hpp. 0x140639100 is (out, the match's AI, the man's number by address, looks, asks) -> out.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "point.hpp"

#define PES_FUNCTIONS(X)                                                                                                          \
  X(140A627E0) X(140A57800) X(140A57710) X(140A57720) X(140A6CF70) X(140A75BE0) X(140A6E3F0) X(140638FB0) X(140A62690)        \
  X(141E532D0) X(140A8F7C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::ball_point::Vec3;
using pes::touch::AddressOf;
using pes::touch::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kKeptPoint = 0x1414, kAnalysisMan = 0x24838, kTeamFlag = 0x6E7;
constexpr uint64_t kFrame = 0x100, kBearingAt = 0x40, kPointAt = 0x50, kArgumentFive = 0x28, kHeadingSlot = 0x100 + kArgumentFive;  // the slot from our frame

class Asked : public pes::ball_point::Match {
 public:
  Asked(PesState& s, uint64_t teams, uint32_t man)
      : s_(s), teams_(teams), man_(man), side_(man >= pes::ball_point::kTeamSize && man < pes::ball_point::kPlayers),
        analysis_(At<uint64_t>(teams + pes::touch::kTeamsAnalysis)) {}

  Vec3 KeptPoint() override { return At<Vec3>(pes::touch::InfoOf(s_, man_) + kKeptPoint); }
  uint32_t ManOnTheBall() override {
    team_ = pes::touch::TeamOf(s_, side_);  // PES takes the side's record before it asks
    return Ask<uint32_t>(pes_fn_140A627E0, teams_, 0);
  }
  bool BallWasPlayedThisTick() override {
    const uint32_t tick = At<uint32_t>(pes::touch::Match() + pes::touch::kMatchTick);
    if (pes::touch::EventBack(s_, teams_, 0).tick != tick) return false;
    const int32_t kind = pes::touch::EventBack(s_, teams_, 0).kind;
    return uint32_t(kind - 1) <= 2 || kind == pes::touch::Event::kPass16;
  }
  uint32_t SidesManForTheBall() override { return At<uint32_t>(team_ + pes::touch::kTeamManForTheBall); }
  uint32_t AnalysisMan() override { return At<uint32_t>(analysis_ + kAnalysisMan); }
  Vec3 Ball() override { return At<Vec3>(analysis_ + pes::touch::kAnalysisBall); }
  Vec3 BallNow() override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A57800, BallObject())); }
  Vec3 BallVelocity() override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A57720, BallObject())); }
  float BallBearing() override { return At<float>(Ask<uint64_t>(pes_fn_140A57710, BallObject())); }
  Vec3 BallAhead(int frames) override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, BallObject(), frames)); }
  Vec3 Position(uint32_t player) override { return pes::touch::MotionOf(s_, player).at; }
  int KindOfCarrier(uint32_t player) override {
    return Ask<int32_t>(pes_fn_140A75BE0, AddressOf(pes::touch::MotionOf(s_, player)));
  }
  bool IsAKick(uint32_t player) override { return Ask<bool>(pes_fn_140A6E3F0, pes::touch::DoingOf(s_, player).action); }
  uint16_t Frame(uint32_t player) override { return pes::touch::DoingOf(s_, player).frame; }
  uint16_t ContactFrame(uint32_t player) override { return pes::touch::DoingOf(s_, player).contact_frame; }
  float KickBearing(uint32_t player) override {
    return At<float>(Ask<uint64_t>(pes_fn_140638FB0, Slot(kBearingAt), teams_, player));
  }
  uint32_t SidesOtherMan() override { return Ask<uint32_t>(pes_fn_140A62690, teams_, side_); }
  bool TeamFlag() override { return At<uint8_t>(team_ + kTeamFlag) != 0; }
  float FpsAsFloat() override { return Ask<float>(pes_fn_141E532D0); }
  Vec3 Stepped(const Vec3& from, float heading, float length_m) override {
    At<Vec3>(Slot(kPointAt)) = from;
    At<float>(Slot(kHeadingSlot)) = heading;  // PES keeps it in its caller's fifth argument slot
    Ask<void>(pes_fn_140A8F7C0, Slot(kPointAt), Slot(kHeadingSlot), length_m);
    return At<Vec3>(Slot(kPointAt));
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Slot(uint64_t at) const { return s_.gpr[RSP] + at; }
  static uint64_t BallObject() { return At<uint64_t>(Main() + pes::touch::kMainBall); }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t man_;
  const int side_;
  const uint64_t analysis_;
  uint64_t team_ = 0;
};

void Run(PesState& s) {
  const uint64_t out = s.gpr[RCX], teams = s.gpr[RDX], entry = s.gpr[RSP];
  const uint32_t man = At<uint32_t>(s.gpr[R8]);
  const bool looks = uint8_t(s.gpr[R9]) != 0, asks = At<uint8_t>(entry + kArgumentFive) != 0;
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, teams, man);
  pes::ball_point::PointForTheBall(match, At<Vec3>(out), man, looks, asks);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140639100, Run, 8, {s.gpr[RCX], 12}, {s.gpr[RSP] + kArgumentFive, 4})
