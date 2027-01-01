// Between PES's match and over.hpp: 0x140632E70, (the pass: giver and receiver, the think and side, the runs' record, the man's place) -> yes.
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "over.hpp"

#define PES_FUNCTIONS(X)                                                                                                    \
  X(140A53F90) X(140632BC0) X(1406324A0) X(140A57800) X(140A62960) X(140A401C0) X(140633350) X(140A627E0) X(140A48A30)     \
  X(140A48A10) X(140A63950) X(140439E50) X(141E532E0) X(1404C8EA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xE8, kGiverPlaceBelow = 0xB0, kReceiverPlaceBelow = 0xA0, kTargetBelow = 0x90;
constexpr uint64_t kOneAbove = 0x10, kNumberAbove = 0x20;  // in its caller's room
constexpr uint64_t kSide = 0x10, kMatchPlay = 0x116C, kRecordState = 0xA2A0, kRecordKind = 0xB88C, kRecordMan = 0x78, kRecordRuns = 0xA2CC,
                   kRunBytes = 52, kRecordTaker = 0x4B10, kRecordMarked = 0xA53C, kRecordFlag = 0x87D0, kTeamMan = 0x78,
                   kAnalysisTarget = 0x2482C, kBallHigh = 0x04, kBallSpeed = 0x18;

class Run {
 public:
  Run(PesState& s)
      : s_(s), entry_(s.gpr[RSP]), pass_(s.gpr[RCX]), context_(s.gpr[RDX]), record_(s.gpr[R8]), nth_(int32_t(s.gpr[R9])),
        player_(uint32_t(At<int32_t>(context_ + kSide) * kTeamSize + nth_)) {}

  bool IsInPlay() const { return At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchPlay) == 1; }
  int Nth() const { return nth_; }
  int32_t RunState() const { return At<int32_t>(record_ + int64_t(nth_) * 4 + kRecordState); }
  bool UnknownStop() {
    At<int32_t>(entry_ + kNumberAbove) = 255;
    return Ask<uint8_t>(pes_fn_140A53F90, Think(), entry_ + kNumberAbove) != 0;
  }
  uint32_t GiverOfTheRun() const { return At<uint32_t>(pass_); }
  uint32_t UnknownOfTheSide() { return Ask<uint32_t>(pes_fn_140632BC0, uint32_t(At<int32_t>(context_ + kSide)), Think()); }
  uint16_t Kind() const { return nth_ < kTeamSize ? At<uint16_t>(record_ + int64_t(nth_) * 2 + kRecordKind) : uint16_t(0); }
  uint32_t TakerOfKindFive() { return Ask<uint32_t>(pes_fn_1406324A0, context_, record_); }
  uint32_t Player() const { return player_; }

  bool IsTheBallOrItsNextHigh(float high) {
    analysis_ = At<uint64_t>(Think() + kTeamsAnalysis);
    ball_ = At<uint64_t>(Main() + kMainBall);
    At<uint64_t>(entry_ + kOneAbove) = ball_;
    const float y = At<float>(ball_ + kBallHigh);
    if (y > 0) return !(y <= high);
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A57800, ball_)).y > high;
  }
  bool IsTheBallFast(float over) const { return At<float>(ball_ + kBallSpeed) > over; }
  uint32_t Expected() { return Ask<uint32_t>(pes_fn_140A62960, Think(), uint32_t(At<int32_t>(context_ + kSide))); }
  uint32_t RecordsMan() const { return At<uint32_t>(record_ + kRecordMan); }
  int32_t Length() {
    const uint64_t run = Ask<uint64_t>(pes_fn_140A401C0, record_ + kRecordRuns + int64_t(nth_) * kRunBytes, 0);
    return At<int32_t>(run + 8) - At<int32_t>(run + 4);
  }
  bool IsTheRunsOwnTaker() const { return At<int32_t>(pass_ + 4) == At<int32_t>(record_ + kRecordTaker); }
  bool UnknownEnd(uint16_t kind) {
    return Ask<uint8_t>(pes_fn_140633350, context_, record_, player_, uint32_t(kind)) != 0;
  }
  uint32_t CarrierOrTheSidesMan() {
    uint32_t man = Ask<uint32_t>(pes_fn_140A627E0, Think(), 0);
    if (man < uint32_t(kPlayers)) return man;
    const uint32_t side = uint32_t(At<int32_t>(context_ + kSide));
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side <= 1 ? uint32_t(side == 0) : 0u);
    return At<uint32_t>(team + kTeamMan);
  }
  float SquaredFrom(uint32_t other) {
    const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Main(), other) + kMotionPosition;
    const Vec3& me = At<Vec3>(Ask<uint64_t>(pes_fn_140A48A10, Main(), player_) + kMotionPosition);
    const float x = me.x - At<Vec3>(his).x, z = me.z - At<Vec3>(his).z;
    return z * z + x * x;
  }
  bool IsMarked() const { return At<uint8_t>(record_ + kRecordMarked) != 0; }
  uint32_t Receiver() const { return At<uint32_t>(pass_ + 4); }
  uint32_t Giver() const { return At<uint32_t>(pass_); }
  void TakeThePlaces() {
    const uint64_t giver = Ask<uint64_t>(pes_fn_140A48A10, Main(), Giver());
    At<Vec3>(entry_ - kGiverPlaceBelow) = At<Vec3>(giver + kMotionPosition);
    const uint64_t receiver = Ask<uint64_t>(pes_fn_140A48A10, Main(), Receiver());
    At<Vec3>(entry_ - kReceiverPlaceBelow) = At<Vec3>(receiver + kMotionPosition);
    mine_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_) + kMotionPosition;
    At<Vec3>(entry_ - kTargetBelow) = At<Vec3>(At<uint64_t>(Think() + kTeamsAnalysis) + kAnalysisTarget);
  }
  bool SomebodyHasTheBall() { return Ask<uint32_t>(pes_fn_140A627E0, Think(), 0) < uint32_t(kPlayers); }
  float GiverFromTheTarget() const { return FromTheTarget(entry_ - kGiverPlaceBelow); }
  float ReceiverFromTheTarget() const { return FromTheTarget(entry_ - kReceiverPlaceBelow); }
  bool UnknownOfTheSideAllows() {
    constexpr int kThirteen = 13, kAnybody = 255;
    return Ask<uint8_t>(pes_fn_140A63950, Think(), uint32_t(At<int32_t>(context_ + kSide)), kThirteen, kAnybody) != 0;
  }
  float BearingFromGiverToHim_LessToReceiver() {
    Ask<void>(pes_fn_140439E50, entry_ + kOneAbove, entry_ - kGiverPlaceBelow, entry_ - kReceiverPlaceBelow);
    Ask<void>(pes_fn_140439E50, entry_ + kNumberAbove, entry_ - kGiverPlaceBelow, mine_);
    return At<float>(entry_ + kNumberAbove) - At<float>(entry_ + kOneAbove);
  }
  int32_t OwnFlag() const { return At<int32_t>(record_ + int64_t(nth_) * 8 + kRecordFlag); }
  int32_t TicksPerSecond() { return Ask<int32_t>(pes_fn_141E532E0); }
  float UnknownOfReceiver() { return Ask<float>(pes_fn_1404C8EA0, analysis_, Receiver(), player_); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Think() const { return At<uint64_t>(context_); }
  float FromTheTarget(uint64_t place) const {
    const Vec3& at = At<Vec3>(place);
    const Vec3& target = At<Vec3>(entry_ - kTargetBelow);
    const float x = at.x - target.x, z = at.z - target.z;
    return std::sqrt(z * z + x * x);
  }

  PesState& s_;
  const uint64_t entry_, pass_, context_, record_;
  const int nth_;
  const uint32_t player_;
  uint64_t analysis_ = 0, ball_ = 0, mine_ = 0;
};

void RunIsOver(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Run he(s);
  s.gpr[RSP] = entry - kFrame;
  const bool over = pes::run_is_over::IsRunOver(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = over;
}

}  // namespace

PES_REPLACE_ANSWERS(140632E70, RunIsOver, 1)
