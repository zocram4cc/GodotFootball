// Between PES's match and may.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../carrier_memory.hpp"
#include "may.hpp"

#define PES_FUNCTIONS(X) X(140A6E1E0) X(140A6E150) X(140A6E1C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchControllers = 0x180, kControllerBytes = 0x74, kControllerMan = 0x20, kControllerComputer = 0x0D;
constexpr uint64_t kFrame = 0x28;

class PesMatch final : public pes::steered_may::Match {
 public:
  PesMatch(PesState& s, uint64_t other) : s_(s), other_(other) {}

  bool HumanSteers(uint32_t man) override {
    const uint64_t controllers = At<uint64_t>(At<uint64_t>(pes::carrier::kMatchMain) + kMatchControllers);
    for (uint32_t i = 0; i < 24; ++i)
      if (At<uint32_t>(controllers + i * kControllerBytes + kControllerMan) == man)
        return At<uint8_t>(controllers + i * kControllerBytes + kControllerComputer) == 0;
    return false;
  }
  bool Move(int which, uint32_t man) override {
    constexpr void (*kMoves[])(PesState&) = {pes_fn_140A6E1E0, pes_fn_140A6E150, pes_fn_140A6E1C0};
    return pes::CallFromPesFrame<bool>(s_, kMoves[which], man);
  }
  int OtherState() override { return At<int32_t>(other_ + 0x5C); }

 private:
  PesState& s_;
  uint64_t other_;
};

// (who, event, other) -> al
void Allowed(PesState& s) {
  const uint64_t who = s.gpr[RCX], event = s.gpr[RDX], other = s.gpr[R8];
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, other);
  const int32_t kind = At<int32_t>(event);
  const int32_t value = kind == 27 ? At<int32_t>(event + 0x844) : 0;
  const bool allowed = pes::steered_may::Allowed(match, kind, value, At<uint32_t>(who + 4), At<uint32_t>(other + 4));
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = allowed;
}

}  // namespace

PES_REPLACE_ANSWERS(1409FA330, Allowed, 1)
