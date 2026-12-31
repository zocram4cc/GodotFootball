// Between PES's match and feint.hpp: the thought of a feint (0x14212D910).
#include <cstdint>
#include <cstring>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "feint.hpp"

#define PES_FUNCTIONS(X) X(14212C0F0) X(14212CB30) X(140A48910) X(140A489F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kInfoAction = 0x20, kClipMotion = 0x01, kSensesNumber = 0x04;
constexpr int kFeintOverMotion = 0x12, kFeintAction = 0x1B;  // INF the motion he leaves the feint by
constexpr int kMoveOnTheSpot = 4, kCarrying = 3, kCarry4 = 4;

// PES's object for this thought.
struct Feinting {
  uint8_t unknown_00[0x40];
  Answer aimed;  // what was built
  int32_t unknown_5C;
  int32_t in_a_feint;
};
static_assert(offsetof(Feinting, aimed) == 0x40 && offsetof(Feinting, unknown_5C) == 0x5C && offsetof(Feinting, in_a_feint) == 0x60);

class Feinter {
 public:
  Feinter(PesState& s, Feinting& self, Answer& answer, const Thought& t, uint64_t t_at) : s_(s), self_(self), answer_(answer), t_(t), t_at_(t_at) {}

  bool IsInAFeint() const { return self_.in_a_feint != 0; }
  bool FindsAFeint() { return CallFromPesFrame<bool>(s_, pes_fn_14212C0F0, AddressOf(self_), t_at_); }
  bool BuildsIt() { return CallFromPesFrame<bool>(s_, pes_fn_14212CB30, AddressOf(self_), AddressOf(answer_), t_at_); }
  void RememberIt() {
    self_.aimed = answer_;
    self_.unknown_5C = At<int32_t>(AddressOf(*t_.senses) + kSensesNumber);
    if (answer_.act == kMoveOnTheSpot) self_.in_a_feint = 1;
  }
  bool FeintIsOver() {
    return At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), uint32_t(t_.he->player)) + kClipMotion) == kFeintOverMotion;
  }
  void ForgetIt() { self_.in_a_feint = 0; }
  bool IsFeinting() { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), uint32_t(t_.he->player)) + kInfoAction) == kFeintAction; }
  void CarryOnAsItWasAimed() {
    answer_ = self_.aimed;
    answer_.act = kCarrying;
    answer_.how = self_.aimed.how;   // the direction stays
    answer_.receiver = kCarry4;     // a carry keeps its move where a pass keeps the mate
  }

 private:
  PesState& s_;
  Feinting& self_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t t_at_;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfAFeintNow(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Feinter he(s, At<Feinting>(s.gpr[RCX]), At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_feint::ThinkOfAFeint(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14212D910, ThinkOfAFeintNow, {s.gpr[RCX] + offsetof(Feinting, aimed), sizeof(Feinting) - offsetof(Feinting, aimed)},
            {s.gpr[RDX], sizeof(Answer)})
