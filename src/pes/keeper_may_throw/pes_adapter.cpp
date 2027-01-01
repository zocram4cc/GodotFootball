// Between PES's match and may_throw.hpp: 0x140A53F90 (the teams, where the asked man's number stands) answers a byte.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "may_throw.hpp"

#define PES_FUNCTIONS(X) \
  X(140A3B320) X(140A3E7D0) X(140A489D0) X(140A48A30) X(140A60530)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::keeper_may_throw;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x28, kFound = 0x30;  // PES's stack below its caller's, and where the event's two numbers are put
constexpr uint64_t kBallByte = 0x2917, kSideSetApart = 0x4BD4;

class Question {
 public:
  Question(PesState& s, uint64_t teams, uint64_t asked_at, uint64_t frame) : s_(s), teams_(teams), asked_at_(asked_at), frame_(frame) {}

  bool FindsTheEvent() {
    const uint64_t events = At<uint64_t>(teams_ + kTeamsBallEvents);
    ball_ = At<uint64_t>(Main() + kMainBall);
    CallFromPesFrame(s_, pes_fn_140A3E7D0, events, frame_ + kFound, 0);
    return CallFromPesFrame<bool>(s_, pes_fn_140A60530, frame_ + kFound);
  }
  uint32_t PointedMan() {
    const uint64_t record = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), At<uint32_t>(frame_ + kFound));
    return CallFromPesFrame<uint32_t>(s_, pes_fn_140A3B320, record, At<uint32_t>(frame_ + kFound + 4));
  }
  // The side is taken from the pointed man.
  bool IsSetApart(uint32_t man) {
    const uint64_t side = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), uint32_t(int32_t(man) >= kNumbers.team));
    return At<int32_t>(side + kSideSetApart + (man % kNumbers.team) * 4) != 0;
  }
  uint32_t AskedAbout() const { return At<uint32_t>(asked_at_); }
  uint8_t BallsByte() const { return At<uint8_t>(ball_ + kBallByte); }

 private:
  PesState& s_;
  const uint64_t teams_, asked_at_, frame_;
  uint64_t ball_ = 0;
};

void MayThrowReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], frame = entry - kFrame;
  Question ask(s, s.gpr[RCX], s.gpr[RDX], frame);
  s.gpr[RSP] = frame;
  const uint8_t answer = MayThrow(ask);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140A53F90, MayThrowReplaced, 1)
