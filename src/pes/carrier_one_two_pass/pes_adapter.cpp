// Between PES's match and one_two_pass.hpp: the thought of a one-two (0x14212AEB0).
#include <cstdint>
#include <cstring>

#include "../angles.hpp"

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "one_two_pass.hpp"

#define PES_FUNCTIONS(X) X(141E532D0) X(140A4E720) X(142128C10) X(142126A80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

using pes::carrier_one_two_pass::Numbers;

enum { RDX = 2, RSP = 4, R8 = 8 };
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
