// Between PES's match and one_two_pass.hpp: the thought of a one-two (0x14212AEB0).
#include <cstdint>
#include <cstring>

#include "../angles.hpp"

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "one_two_pass.hpp"

#define PES_FUNCTIONS(X) X(141E532D0) X(140A4E720) X(142128C10) X(142126A80) X(140A714E0) X(142124950)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

using pes::carrier_one_two_pass::Numbers;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x58;           // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kSensesMovingTo = 0x34;  // degrees; INF the way he moves
constexpr uint32_t kNoMate = 0xFF;

class Passer {
 public:
  Passer(PesState& s, Answer& answer, const Thought& t, uint64_t t_at) : s_(s), answer_(answer), t_(t), t_at_(t_at) {}

  bool IsSomebodyAhead(const Numbers& n) {
    constexpr float kRound = 0.5f, kHalfTurn = 180;
    const uint32_t ticks = uint32_t(int64_t(CallFromPesFrame<float>(s_, pes_fn_141E532D0) * n.ahead_in_s + kRound));
    return CallFromPesFrame<bool>(s_, pes_fn_140A4E720, t_.teams, uint32_t(t_.he->player), t_.he->heading, kHalfTurn, n.look_ahead_m,
                                  uint32_t(uint8_t(ticks)), 1, 0.0f);
  }
  bool IsTurnedFromTheAttack(float degrees) const {
    return std::abs(pes::Signed(At<float>(AddressOf(*t_.senses) + kSensesMovingTo) - t_.he->heading)) > degrees;
  }
  bool CanRunOn() { return CallFromPesFrame<bool>(s_, pes_fn_142128C10, t_at_); }
  bool FindTheMate() {
    mate_ = CallFromPesFrame<uint32_t>(s_, pes_fn_142126A80, t_at_);
    return mate_ != kNoMate;
  }
  void PassAndRun() { answer_.act = kPass, answer_.receiver = int32_t(mate_), answer_.how = kToFeet, answer_.one_two = 1; }

 private:
  PesState& s_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t t_at_;
  uint32_t mate_ = kNoMate;
};

// The men of his side in PES's ranking by how far forward they are (0x140A714E0), and whether one can give the ball back (0x142124950).
class Side {
 public:
  Side(PesState& s, uint64_t t_at) : s_(s), t_(At<Thought>(t_at)), t_at_(t_at), side_(SideOf(uint32_t(t_.he->player))) {
    ranking_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714E0, At<uint64_t>(t_.teams + kTeamsAnalysis), int(t_.he->forward));
  }
  int MenByForwardness() const {
    constexpr uint64_t kCounts = 0xB0;  // of a ranking: how many of each side it holds
    return At<uint8_t>(ranking_ + kCounts + uint64_t(side_));
  }
  uint32_t ManByForwardness(int rank) const {
    constexpr uint64_t kEntry = 8;  // a number, then a value
    return At<uint32_t>(ranking_ + (rank < kTeamSize ? kEntry * uint64_t(side_ * kTeamSize + rank) : 0));
  }
  bool CanGiveItBack(uint32_t mate) { return CallFromPesFrame<bool>(s_, pes_fn_142124950, t_at_, mate); }

 private:
  PesState& s_;
  const Thought& t_;
  const uint64_t t_at_;
  const int side_;
  uint64_t ranking_ = 0;
};

// (what he knows) -> the mate's number
void TheMateOfAOneTwo(PesState& s) {
  const uint64_t t_at = s.gpr[RCX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Side side(s, t_at);
  const uint32_t mate = pes::carrier_one_two_pass::TheFirstWhoCanGiveItBack(side);
  s.gpr[RSP] = entry;
  s.gpr[0] = mate;
}

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfPassingAndRunning(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Passer he(s, At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_one_two_pass::ThinkOfAOneTwo(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14212AEB0, ThinkOfPassingAndRunning, {s.gpr[RDX], sizeof(Answer)})
PES_REPLACE_ANSWERS(142126A80, TheMateOfAOneTwo, 1)
