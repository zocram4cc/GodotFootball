// Between PES's match and to_target.hpp: the thought of the man a ball behind the line is meant for (0x14212B9E0).
#include <cstdint>
#include <cstring>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "to_target.hpp"

#define PES_FUNCTIONS(X) X(14063C560) X(142118D20) X(140474C40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0xB8;                  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kBearing = 0x20, kHim = 0x30;  // where on it PES keeps what it lends to its callees
constexpr int kBehindTheLine = 9;
constexpr int kCarrying = 3, kCarry = 4;  // carrier_dribble's answer and move

class Aimed {
 public:
  Aimed(PesState& s, Answer& answer, const Thought& t, uint64_t stack) : s_(s), answer_(answer), t_(t), stack_(stack) {}

  bool PlansToPlayBehindTheLine() const { return t_.plans->chosen == kBehindTheLine; }
  bool AimsAtAnotherMan() {
    target_ = uint32_t(t_.plans->aims_at);
    if (!IsPlayer(target_) || target_ == uint32_t(t_.he->player)) return false;
    CallFromPesFrame(s_, pes_fn_14063C560, stack_ + kHim, t_.teams, target_);  // him, as a man sees himself
    return true;
  }
  bool HasTheBall() const { return t_.senses->has_the_ball != 0; }
  bool HeCanGetIt() {
    return CallFromPesFrame<uint32_t>(s_, pes_fn_142118D20, t_.view + kViewPasses, At<Himself>(stack_ + kHim).unknown_04) == kCanGetIt;
  }
  void PassToHim() {
    answer_.act = kPass, answer_.receiver = int32_t(target_), answer_.how = kToFeet;
    answer_.one_two = 0, answer_.unknown_11 = 0, answer_.into_space = 0;
    std::memset(answer_.unknown_13, 0, 3);
  }
  void CarryTowardsHim() {
    answer_.act = kCarrying;
    answer_.one_two = 0, answer_.unknown_11 = 0, answer_.into_space = 0;
    const uint64_t bearing = CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, AddressOf(t_.senses->ball), stack_ + kBearing,
                                                        AddressOf(At<Himself>(stack_ + kHim).position));
    answer_.receiver = kCarry;                          // the answer's move
    std::memcpy(&answer_.how, &At<float>(bearing), 4);  // and its direction
  }

 private:
  PesState& s_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t stack_;
  uint32_t target_ = 0;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfTheTarget(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Aimed he(s, At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_to_target::ThinkOfTheManAimedFor(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14212B9E0, ThinkOfTheTarget, {s.gpr[RDX], sizeof(Answer)})
