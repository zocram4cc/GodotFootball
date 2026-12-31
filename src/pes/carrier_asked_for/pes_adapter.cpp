// Between PES's match and asked_for.hpp: the thought of playing to a man who asks for the ball (0x14212B230).
#include <cstdint>
#include <cstring>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "asked_for.hpp"

#define PES_FUNCTIONS(X) X(140507740) X(142118D20) X(140479470) X(140A489F0) X(140A48910) X(140A48A10) X(140A6E470) X(142124FC0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0xF8;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kMatchPlay = 0x116C, kMatchUnknown1480 = 0x1480, kMatchRestart = 0x1554, kMatchTaker = 0x173C, kMatchSecondTaker = 0x1740;
constexpr uint64_t kMainPads = 0x180;
constexpr uint64_t kHimselfDoesNotAnswer = 0x58;  // OPEN what sets it
constexpr uint64_t kInfoAsks = 0x04, kInfoHowHeWantsIt = 0x08, kInfoFlags = 0x0C;
constexpr int kWaitsForARestart = 3, kKickOff = 1, kFreeKick = 5, kPenalty = 6;  // the match's play and its restarts
constexpr int kUnknownMotion60 = 0x60;
constexpr int kAskedFor = 7, kHowToBeWorkedOut = 4;  // the answer's act, and a way still to be chosen

class Asked {
 public:
  Asked(PesState& s, uint64_t thought, Answer& answer, const Thought& t, uint64_t t_at)
      : s_(s), thought_(thought), answer_(answer), t_(t), t_at_(t_at), me_(uint32_t(t.he->player)), side_(me_ >= kTeamSize && me_ < kPlayers ? kTeamSize : 0),
        match_(At<uint64_t>(Main() + kMainMatch)), analysis_(At<uint64_t>(t.teams + kTeamsAnalysis)) {}

  bool ARestartWaits() const { return At<int32_t>(match_ + kMatchPlay) == kWaitsForARestart; }

  // Never at a kick-off or a penalty; at a free kick the taker, or a second man while the taker does something of his own, and both only while
  // they are ready; at any other restart the taker alone.
  bool MayAnswerAtThisRestart() {
    const int restart = At<int32_t>(match_ + kMatchRestart);
    const uint32_t taker = At<uint32_t>(match_ + kMatchTaker), second = At<uint32_t>(match_ + kMatchSecondTaker);
    if (restart == kKickOff || restart == kPenalty) return false;
    if (restart != kFreeKick) return me_ == taker;
    if (me_ != taker && !(At<int32_t>(match_ + kMatchUnknown1480) != 0 &&
                          At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), taker) + 0x5D0) == kUnknownMotion60))
      return false;
    return IsReady(taker) && IsReady(second);
  }

  bool DoesNotAnswer() const { return At<uint8_t>(AddressOf(*t_.he) + kHimselfDoesNotAnswer) != 0; }

  uint32_t Caller(int nth) {
    if (callers_ == 0) callers_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140507740, analysis_, me_);
    return At<uint32_t>(callers_ + uint64_t(side_ + nth) * 8);
  }
  bool IsAnotherMan(uint32_t mate) const { return IsPlayer(mate) && mate != me_; }
  uint32_t Reach(uint32_t mate) { return CallFromPesFrame<uint32_t>(s_, pes_fn_142118D20, t_.view + kViewPasses, mate % kTeamSize); }
  bool CanGetIt(uint32_t reach) const { return reach == kCanGetIt; }
  bool IsSteeredByAHuman(uint32_t mate) { return CallFromPesFrame<bool>(s_, pes_fn_140479470, At<uint64_t>(Main() + kMainPads), mate); }
  static bool IsOnlyHeldBack(uint32_t reach) { return reach - 3 <= 3 && reach != kTakesTheKick; }  // 3, off the pitch, offside
  bool IsAsking(uint32_t mate) { return At<uint8_t>(Info(mate) + kInfoAsks) != 0; }

  void PlayToHim(uint32_t mate) {
    int how = At<int32_t>(Info(mate) + kInfoHowHeWantsIt);
    answer_.act = kAskedFor, answer_.receiver = int32_t(mate), answer_.how = how;
    answer_.one_two = 0, answer_.unknown_11 = 0, answer_.into_space = 0;
    answer_.unknown_13[0] = 1, answer_.unknown_13[1] = 0, answer_.unknown_13[2] = 0;
    if (how == kHowToBeWorkedOut) answer_.how = CallFromPesFrame<int>(s_, pes_fn_142124FC0, thought_, mate, t_at_);
    if (At<uint32_t>(Info(mate) + kInfoFlags) & 1) answer_.unknown_11 = 1;
  }

 private:
  uint64_t Info(uint32_t player) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), player); }
  // A man without a number or a motion is taken as ready.
  bool IsReady(uint32_t player) {
    if (!IsPlayer(player)) return true;
    const uint64_t clip = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), player);
    return !clip || CallFromPesFrame<bool>(s_, pes_fn_140A6E470, int(At<int8_t>(clip + 1)));
  }

  PesState& s_;
  const uint64_t thought_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t t_at_;
  const uint32_t me_, side_;
  const uint64_t match_, analysis_;
  uint64_t callers_ = 0;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfWhoAsks(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Asked he(s, s.gpr[RCX], At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_asked_for::ThinkOfWhoAsksForIt(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14212B230, ThinkOfWhoAsks, {s.gpr[RDX], sizeof(Answer)})
