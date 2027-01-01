// Between PES's match and restart_kick.hpp: the thought of the man at a restart (0x142135C50).
#include <cstdint>
#include <cstring>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "restart_kick.hpp"

#define PES_FUNCTIONS(X) X(140A3E940) X(142135BB0) X(142135B10) X(140479470) X(141F9C3B0) X(140A59AF0) X(142137460) X(142136F00) X(142135EE0) X(142136330) X(1421373A0) X(142137180)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

using namespace pes::carrier_restart_kick;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x48;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kMainPads = 0x180, kMainUnknown400 = 0x400;
constexpr uint64_t kMatchFrame = 0x1198, kMatchRestartOn = 0x11B2, kMatchSecondStep = 0x11C5, kMatchSecondKick = 0x11C6;
constexpr uint64_t kMatchUnknown1480 = 0x1480, kMatchRestart = 0x1554, kMatchTaker = 0x173C, kMatchSecondTaker = 0x1740;
constexpr uint64_t kThoughtWaited = 0x40, kThoughtCount = 0x4C, kHimselfGoesAtOnce = 0x58;
constexpr int kEventWaitedFor = 0x10, kNoEvent = 0x37;

class Taker {
 public:
  Taker(PesState& s, uint64_t thought, uint64_t out, const Thought& t, uint64_t t_at, uint64_t entry)
      : s_(s), thought_(thought), out_(out), t_(t), t_at_(t_at), entry_(entry), match_(At<uint64_t>(Main() + kMainMatch)),
        events_(At<uint64_t>(t.teams + kTeamsBallEvents)), me_(uint32_t(t.he->player)) {}

  bool IsARestartOn() const { return At<uint8_t>(match_ + kMatchRestartOn) != 0; }
  void NoteTheWait() {  // ticks since the event a taker waits for (OPEN which)
    const uint64_t event = Ask<uint64_t>(pes_fn_140A3E940, events_, kEventWaitedFor);
    if (At<int32_t>(event) != kNoEvent) At<int32_t>(thought_ + kThoughtWaited) = At<int32_t>(match_ + kMatchFrame) - At<int32_t>(event + 8);
  }
  bool IsHeldBack() { return Ask<bool>(pes_fn_142135BB0, t_at_); }      // OPEN what holds him
  bool IsHeldBackToo() { return Ask<bool>(pes_fn_142135B10, t_at_); }  // OPEN
  int RestartKind() const { return At<int32_t>(match_ + kMatchRestart); }
  bool IsAtAFreeKickOfTwo() const { return RestartKind() == kFreeKick && At<int32_t>(match_ + kMatchUnknown1480) != 0; }
  bool IsTheTaker() const { return me_ == At<uint32_t>(match_ + kMatchTaker); }
  bool IsTheSecondMan() const { return me_ == At<uint32_t>(match_ + kMatchSecondTaker); }
  bool SecondMansStep() const { return At<uint8_t>(match_ + kMatchSecondStep) != 0; }  // INF
  bool SecondMansKick() const { return At<uint8_t>(match_ + kMatchSecondKick) != 0; }  // INF
  bool GoesAtOnce() const { return At<uint8_t>(AddressOf(*t_.he) + kHimselfGoesAtOnce) != 0; }
  bool IsSteeredSecondMan() {
    return Ask<bool>(pes_fn_140479470, At<uint64_t>(Main() + kMainPads), At<uint32_t>(match_ + kMatchSecondTaker));
  }
  // An object of the match's (+0x400 of PES's main) may still call him on.
  bool IsCalledOnAnyway() {
    const uint64_t caller = At<uint64_t>(Main() + kMainUnknown400);
    return caller && Ask<bool>(pes_fn_141F9C3B0, caller) && !Ask<bool>(pes_fn_140A59AF0, caller, me_);
  }
  void CountTheThought() { ++At<int32_t>(thought_ + kThoughtCount); }

  void ThrowIn() { Do(pes_fn_142137460, thought_, out_, t_at_); }
  // The other kicks are left to run where this thought's caller stands, as PES does.
  void GoalKick() { HandOver(pes_fn_142136F00); }
  void Corner() { HandOver(pes_fn_142135EE0); }
  void FreeKick() { HandOver(pes_fn_142136330); }
  void Penalty() { HandOver(pes_fn_1421373A0); }
  void KickOff() { HandOver(pes_fn_142137180); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  void Do(void (*function)(PesState&), Arguments... arguments) {
    CallFromPesFrame(s_, function, arguments...);
  }
  void HandOver(void (*function)(PesState&)) {
    const uint64_t here = s_.gpr[RSP];
    s_.gpr[RSP] = entry_ + 8;
    Do(function, thought_, out_, t_at_);
    s_.gpr[RSP] = here;
  }

  PesState& s_;
  const uint64_t thought_, out_;
  const Thought& t_;
  const uint64_t t_at_, entry_, match_, events_;
  const uint32_t me_;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkAtARestart(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Taker he(s, s.gpr[RCX], s.gpr[RDX], At<Thought>(s.gpr[R8]), s.gpr[R8], entry);
  s.gpr[RSP] = entry - kFrame;
  ThinkOfTheRestart(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(142135C50, ThinkAtARestart, {s.gpr[RCX] + kThoughtWaited, 0x10}, {s.gpr[RDX], sizeof(Answer)})
