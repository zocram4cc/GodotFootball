// Between PES's match and long_ball.hpp: the thought of a long ball (0x14212AD40).
#include <cstdint>
#include <cstring>

#include "../better_play.hpp"
#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "long_ball.hpp"

#define PES_FUNCTIONS(X) X(142128A20) X(1421240B0) X(142118C90)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x48;           // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kViewInDanger = 0x31C1;
constexpr uint64_t kThoughtMate = 0x44;     // the mate he has in mind, kept by PES's object
constexpr int kLongPlan = 6, kSideChangePlan = 7;

class Long {
 public:
  Long(PesState& s, uint64_t thought, Answer& answer, const Thought& t, uint64_t t_at)
      : s_(s), mate_(At<uint32_t>(thought + kThoughtMate)), answer_(answer), t_(t), t_at_(t_at) {}

  bool IsInDanger() const { return At<uint8_t>(t_.view + kViewInDanger) != 0; }
  bool HasTheBall() const { return t_.senses->has_the_ball != 0; }
  float BallHeight() const { return t_.senses->ball.y; }
  bool HasAMateInMind() const { return IsPlayer(mate_); }
  bool PlansLongOrAcross() const { return t_.plans->chosen == kLongPlan || t_.plans->chosen == kSideChangePlan; }
  void TakeTheManAimedFor() {
    const uint32_t aimed = uint32_t(t_.plans->aims_at);
    if (IsPlayer(aimed) && CallFromPesFrame<bool>(s_, pes_fn_1421240B0, aimed, t_at_, 0, 0, 0)) mate_ = aimed;
  }
  void LookForAMate() { mate_ = CallFromPesFrame<uint32_t>(s_, pes_fn_142128A20, t_at_, 0, 0, 0); }  // OPEN what it weighs
  bool MateIsOpenEnoughForHisFeet() {
    constexpr int kShortPassing = 1, kOpenForShortPassing = 3, kOpenForLongPassing = 4;
    const uint64_t pass = CallFromPesFrame<uint64_t>(s_, pes_fn_142118C90, t_.view + kViewPasses, mate_ % kTeamSize);
    return At<PassTo>(pass).openness >= (t_.he->build_up == kShortPassing ? kOpenForShortPassing : kOpenForLongPassing);
  }
  // Always in PES. With the step of BetterPlay, from his own half and out of danger, only to a man nobody is near.
  bool MayGoHigh() const {
    if (!pes::better_play::Has(pes::better_play::kLongOnlyToAFreeMan) || IsInDanger() || t_.senses->ball.x * t_.he->forward >= 0) return true;
    const uint64_t near_him = At<uint64_t>(t_.teams + kTeamsAnalysis) + pes::touch::kAnalysisDistances + pes::touch::kDistancesBytes * mate_;
    return At<pes::touch::Ranking>(near_him).men[t_.he->side == 0][0].value >= pes::better_play::kFreeFor_m * pes::better_play::kFreeFor_m;
  }
  void PassToFeet() { Pass(kToFeet); }
  void PassHigh() {
    Pass(kHigh);
    answer_.unknown_13[1] = 1;
  }

 private:
  void Pass(How how) {
    answer_.act = kPass, answer_.receiver = int32_t(mate_), answer_.how = how;
    answer_.one_two = 0, answer_.unknown_11 = 0, answer_.into_space = 0;
    std::memset(answer_.unknown_13, 0, 3);
  }

  PesState& s_;
  uint32_t& mate_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t t_at_;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfGoingLong(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Long he(s, s.gpr[RCX], At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_long_ball::ThinkOfALongBall(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14212AD40, ThinkOfGoingLong, {s.gpr[RCX] + kThoughtMate, 4}, {s.gpr[RDX], sizeof(Answer)})
