// Between PES's match and rules.hpp (0x140677580): (what is at hand about a man, the record to fill) -> whether the ball will be by him.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A6E3F0) X(140A6E5E0) X(140A57720) X(141E532D0) X(140A6CF70)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::ball_at_action_end;
namespace touch = pes::touch;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's
// What is at hand (rcx), what his body does, and the record to fill (rdx).
constexpr uint64_t kAtHandMotion = 0x00, kAtHandBody = 0x10, kAtHandEvents = 0x48, kAtHandMatch = 0x50, kAtHandBall = 0x58;
constexpr uint64_t kBodyKind = 0x01, kBodyFramesDone = 0x1A, kBodyFrames = 0x1C;
constexpr uint64_t kFoundYes = 0x00, kFoundAlso = 0x03, kFoundTicks = 0x0C, kFoundBall = 0x10;

class Man {
 public:
  Man(PesState& s, uint64_t at_hand) : s_(s), at_hand_(at_hand), body_(At<uint64_t>(at_hand + kAtHandBody)) {}

  int Kind() const { return At<uint8_t>(body_ + kBodyKind); }
  int Frames() const { return At<uint16_t>(body_ + kBodyFrames); }
  int FramesDone() const { return At<uint16_t>(body_ + kBodyFramesDone); }
  bool KindIsPickedOut() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E3F0, int32_t{At<int8_t>(body_ + kBodyKind)}); }
  bool KindIsLetThrough() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E5E0, int32_t{At<int8_t>(body_ + kBodyKind)}); }
  int TicksSinceTheLastEvent() {
    const uint32_t now = At<uint32_t>(At<uint64_t>(at_hand_ + kAtHandMatch) + touch::kMatchTick);
    const uint64_t event = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(at_hand_ + kAtHandEvents), 0);
    return static_cast<int32_t>(now - At<uint32_t>(event + 0x10));
  }
  Place BallMoves() { return At<Place>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57720, Ball())); }
  float TicksPerSecond() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  Place BallInTicks(int ticks) { return At<Place>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, Ball(), ticks)); }
  Place Stands() const { return At<Place>(At<uint64_t>(at_hand_ + kAtHandMotion) + offsetof(touch::Motion, at)); }

 private:
  uint64_t Ball() const { return At<uint64_t>(at_hand_ + kAtHandBall); }

  PesState& s_;
  const uint64_t at_hand_, body_;
};

void AskedWhetherTheBallIsByHim(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint64_t record = s.gpr[RDX];
  Man man(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  Found found;
  const bool by = IsBallByAtTheEnd(man, found);
  s.gpr[RSP] = entry;
  if (by) {
    At<uint8_t>(record + kFoundAlso) = 1;
    At<uint8_t>(record + kFoundYes) = 1;
    At<Place>(record + kFoundBall) = found.ball;
    At<int32_t>(record + kFoundTicks) = found.ticks_left;
  }
  s.gpr[RAX] = by ? 1 : 0;
}

}  // namespace

PES_REPLACE_ANSWERS(140677580, AskedWhetherTheBallIsByHim, 1, {s.gpr[RDX], 4}, {s.gpr[RDX] + kFoundTicks, 16})
