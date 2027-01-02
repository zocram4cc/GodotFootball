// Between PES's match and here.hpp: 0x140A6D420 (the teams, the man, the wanted action) answers an action.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "here.hpp"

#define PES_FUNCTIONS(X) \
  X(140A3E190) X(140A3E7D0) X(140A48910) X(140A60300) X(140A62FE0) X(140A6D120)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::action_here;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x58;  // PES's stack below its caller's; the locals below lie where PES has them
constexpr uint64_t kHisPoint = 0x60, kAction = 0x70, kEventOut = 0x78;
constexpr uint64_t kActionList = 0x1426486A0, kActionFlags = 0x1426484F0, kClipMotion = 0x01, kMatchState = 0x116C;

class Man {
 public:
  Man(PesState& s, uint64_t teams, uint32_t player, uint64_t frame) : s_(s), teams_(teams), player_(player), frame_(frame) {}

  int Listed(int wanted) const { return At<int32_t>(kActionList + int64_t(wanted) * 4); }
  bool IsSomebody() const { return teams_ != 0 && player_ != uint32_t(kNumbers.nobody); }
  void LookAtHisClip() {
    events_ = At<uint64_t>(teams_ + kTeamsBallEvents);
    match_ = At<uint64_t>(Main() + kMainMatch);
    clip_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), player_);
  }
  bool IsMatchAtOne() const { return At<int32_t>(match_ + kMatchState) == kNumbers.match_at_one; }
  int ChangedByTheMatch(int action) {
    At<int32_t>(frame_ + kAction) = action;
    CallFromPesFrame(s_, pes_fn_140A6D120, teams_, player_, frame_ + kAction);
    return At<int32_t>(frame_ + kAction);
  }
  int Clip() const { return At<uint8_t>(clip_ + kClipMotion); }
  bool IsTheEventKind(int kind) {
    return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, events_, 0)) == kind;
  }
  bool IsTheEventHis() {
    At<uint64_t>(frame_ + kHisPoint) = CallFromPesFrame<uint64_t>(s_, pes_fn_140A62FE0, teams_, player_);
    const uint64_t event = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E7D0, events_, frame_ + kEventOut, 0);
    return CallFromPesFrame<bool>(s_, pes_fn_140A60300, event, frame_ + kHisPoint);
  }
  uint32_t FlagsOf(int action) const { return At<uint32_t>(kActionFlags + int64_t(action) * 4); }

 private:
  PesState& s_;
  const uint64_t teams_;
  const uint32_t player_;
  const uint64_t frame_;
  uint64_t events_ = 0, match_ = 0, clip_ = 0;
};

void ActionHereReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], frame = entry - kFrame;
  Man he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]), frame);
  const int wanted = int(uint32_t(s.gpr[R8]));
  s.gpr[RSP] = frame;
  const int action = ActionHere(he, wanted);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint32_t(action);
}

}  // namespace

PES_REPLACE_ANSWERS(140A6D420, ActionHereReplaced, 4)
