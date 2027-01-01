// Between PES's match and restart.hpp (0x140926E40).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "restart.hpp"

#define PES_FUNCTIONS(X) X(1409232C0) X(14092E7E0) X(14092F5B0) X(14092F320)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kBrainMan = 0x18, kBrainFlag = 0xC76D, kStateStoppage = 0x11B0, kStateNamedSide = 0x1558;

class Brain {
 public:
  Brain(PesState& s, uint64_t brain, uint64_t state, uint64_t told) : s_(s), brain_(brain), state_(state), told_(told) {}

  uint8_t State() const { return At<uint8_t>(state_ + kStateStoppage); }
  uint32_t NamedSide() const { return At<uint32_t>(state_ + kStateNamedSide); }
  uint32_t Side() const {
    const int man = At<int32_t>(brain_ + kBrainMan);
    return man >= 11 && man < 22 ? 1 : 0;
  }
  void Acts() {
    CallFromPesFrame(s_, pes_fn_1409232C0, brain_, 0u, -1.0f);
    CallFromPesFrame(s_, pes_fn_14092E7E0, brain_, 1u);
    CallFromPesFrame(s_, pes_fn_14092F5B0, brain_, told_, uint32_t(At<uint8_t>(brain_ + kBrainFlag) == 0));
    CallFromPesFrame(s_, pes_fn_14092F320, brain_, told_);
  }

 private:
  PesState& s_;
  const uint64_t brain_, state_, told_;
};

// (the brain, the match's state, what it is told)
void ActAtTheStoppage(PesState& s) {
  const uint64_t entry = s.gpr[RSP], state = s.gpr[RDX];
  if (state == 0) return;
  Brain brain(s, s.gpr[RCX], state, s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  pes::brain_restart::ActAtTheStoppage(brain);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(140926E40, ActAtTheStoppage)
