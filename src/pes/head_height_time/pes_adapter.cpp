// Between PES's match and time.hpp: when the ball comes down to where a man could head it (0x140507770).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "time.hpp"

#define PES_FUNCTIONS(X) X(140A489F0) X(14124DAD0) X(140A57450) X(140A57800) X(140A6CF70) X(140A6CF90)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x58;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kOut = 0x20, kCardHeightCm = 0x31, kY = 4;

class Ball {
 public:
  Ball(PesState& s, uint64_t ball, uint64_t entry) : s_(s), ball_(ball), entry_(entry) {}
  float RiseNow() { return RiseAt(0); }
  float RiseAt(int tick) { return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57450, ball_, entry_ - kFrame + kOut, uint32_t(tick)) + kY); }
  float HeightNow() { return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, ball_) + kY); }
  float HeightAt(int tick) { return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_, uint32_t(tick)) + kY); }
  // PES jumps on to its own function here: it runs where this one was called.
  int TickItDropsTo(float height) {
    const uint64_t here = s_.gpr[RSP];
    s_.gpr[RSP] = entry_ + 8;
    const int tick = CallFromPesFrame<int>(s_, pes_fn_140A6CF90, ball_, height);
    s_.gpr[RSP] = here;
    return tick;
  }

 private:
  PesState& s_;
  const uint64_t ball_, entry_;
};

// (.., the man) -> the tick
void When(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  const uint64_t card = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), player));
  const float reach = pes::head_height_time::ReachOf(At<uint8_t>(card + kCardHeightCm));
  Ball ball(s, At<uint64_t>(Main() + kMainBall), entry);
  const int tick = pes::head_height_time::TickItCanBeHeaded(ball, reach);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint32_t(tick);
}

}  // namespace

PES_REPLACE_ANSWERS(140507770, When, 4)
