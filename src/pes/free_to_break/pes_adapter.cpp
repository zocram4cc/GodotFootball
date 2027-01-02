// Between PES's match and free.hpp: 0x1405AA6B0, (the think, a player) -> yes or no.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "free.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A627E0) X(1405969B0) X(140A714E0) X(140A48A10) X(140A4C720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x38;
constexpr uint64_t kTeamFlags = 0x4C00, kTeamDirection = 0x254, kAnalysisTarget = 0x2482C, kAnalysisOfSide = 0x40, kSideBytes = 20,
                   kGrades = 0xB2, kFieldBoxLine = 0x18;

class Man {
 public:
  Man(PesState& s)
      : s_(s), think_(s.gpr[RCX]), player_(uint32_t(s.gpr[RDX])),
        side_(int32_t(player_) >= kTeamSize && int32_t(player_) < kPlayers) {}

  int32_t HisFlag() {
    const uint32_t nth = IsAPlayer() ? player_ % kTeamSize : 0;
    return At<int32_t>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_) + kTeamFlags + 4 * nth);
  }
  bool SomebodyHasTheBall() { return Ask<uint32_t>(pes_fn_140A627E0, think_, 0) < uint32_t(kPlayers); }
  bool FindTheReceiver() {
    receiver_ = Ask<uint32_t>(pes_fn_1405969B0, think_, side_);
    return receiver_ < uint32_t(kPlayers);
  }
  void LookAtHisSide() {
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    analysis_ = At<uint64_t>(think_ + kTeamsAnalysis);
    direction_ = At<uint8_t>(team + kTeamDirection);
    grades_ = Ask<uint64_t>(pes_fn_140A714E0, analysis_, direction_);
  }
  bool IsAPlayer() const { return player_ < uint32_t(kPlayers); }
  uint8_t Grade() const { return At<uint8_t>(grades_ + player_ + kGrades); }
  float HisX() {
    if (!motion_) motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    return At<Vec3>(motion_ + kMotionPosition).x;
  }
  int8_t Direction() const { return int8_t(direction_); }
  float BoxLine() const { return At<float>(At<uint64_t>(Main() + kMainField) + kFieldBoxLine); }
  float TargetX() const { return At<float>(analysis_ + kAnalysisTarget); }
  float TheirNumber() const { return At<float>(analysis_ + kAnalysisOfSide + uint64_t(side_ ^ 1) * kSideBytes); }
  bool IsShortOf(float one, float other, float slack) { return Ask<uint8_t>(pes_fn_140A4C720, one, other, direction_, slack) != 0; }
  float ReceiverX() {
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A48A10, Main(), receiver_) + kMotionPosition).x;
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t think_;
  const uint32_t player_, side_;
  uint64_t analysis_ = 0, grades_ = 0, motion_ = 0;
  uint32_t receiver_ = 0;
  uint8_t direction_ = 0;
};

void FreeToBreak(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s);
  s.gpr[RSP] = entry - kFrame;
  const bool is_free = pes::free_to_break::IsFreeToBreak(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = is_free;
}

}  // namespace

PES_REPLACE_ANSWERS(1405AA6B0, FreeToBreak, 1)
