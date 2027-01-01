// Between PES's match and whose.hpp: 0x14052C440 (an object with the teams and a side at +0x10, the man) answers a byte.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "whose.hpp"

#define PES_FUNCTIONS(X) \
  X(140A3E900) X(140A48A30) X(140A627E0) X(140A62EA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::their_ball_man;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x28, kEventOut = 0x40;  // PES's stack below its caller's; the event is put at +0x40
constexpr uint64_t kAskerSide = 0x10, kSideKeptMan = 0x78;

class Question {
 public:
  Question(PesState& s, uint64_t asker, uint64_t frame) : s_(s), asker_(asker), frame_(frame) {}

  uint32_t Holder() { return CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, At<uint64_t>(asker_), 0); }
  uint32_t OtherSidesMan() {
    const uint32_t side = At<uint32_t>(asker_ + kAskerSide);
    const uint32_t other = side <= 1 ? side == 0 : 0;
    return At<uint32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), other) + kSideKeptMan);
  }
  uint32_t LastEventsMan() {
    const uint64_t teams = At<uint64_t>(asker_);
    const uint64_t event = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E900, At<uint64_t>(teams + kTeamsBallEvents), frame_ + kEventOut);
    return CallFromPesFrame<uint32_t>(s_, pes_fn_140A62EA0, teams, At<uint64_t>(event));
  }

 private:
  PesState& s_;
  const uint64_t asker_, frame_;
};

void TheirBallManReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], frame = entry - kFrame;
  Question ask(s, s.gpr[RCX], frame);
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = frame;
  const bool is = IsTheirBallMan(ask, man);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = is;
}

}  // namespace

PES_REPLACE_ANSWERS(14052C440, TheirBallManReplaced, 1)
