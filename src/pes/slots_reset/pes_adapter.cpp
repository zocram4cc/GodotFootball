// 0x14210E5F0 as PES calls it: (the object). Only this file touches PES.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "reset.hpp"

#define PES_FUNCTIONS(X)                                                                                                        \
  X(142119D20) X(14211EE30) X(14063A3B0) X(142119330) X(1415595D0) X(14211BF60) X(142117340) X(1421105B0) X(14211F010)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
namespace empty = pes::slots_reset;
enum { RCX = 1 };

class Ask final : public empty::Asks {
 public:
  Ask(PesState& s, uint64_t self) : s_(s), self_(self) {}
  void SetByte(uint64_t at, uint8_t value) override { At<uint8_t>(self_ + at) = value; }
  void SetHalf(uint64_t at, uint16_t value) override { At<uint16_t>(self_ + at) = value; }
  void SetWord(uint64_t at, uint32_t value) override { At<uint32_t>(self_ + at) = value; }
  void SetLong(uint64_t at, uint64_t value) override { At<uint64_t>(self_ + at) = value; }
  void ResetParts() override {
    CallFromPesFrame(s_, pes_fn_142119D20, self_ + 0x41E8);
    CallFromPesFrame(s_, pes_fn_142119D20, self_ + 0x4204);
    CallFromPesFrame(s_, pes_fn_14211EE30, self_ + 0x3E20);
    CallFromPesFrame(s_, pes_fn_14063A3B0, self_ + 0x78);
    CallFromPesFrame(s_, pes_fn_142119330, self_ + 0xEC);
    CallFromPesFrame(s_, pes_fn_1415595D0, self_ + 0x32B0);
    CallFromPesFrame(s_, pes_fn_14211BF60, self_ + 0x32C0);
    CallFromPesFrame(s_, pes_fn_142117340, self_ + 0x14);
  }
  void EndSlot(int slot) override {
    const uint64_t object = CallFromPesFrame<uint64_t>(s_, pes_fn_1421105B0, self_, slot);
    if (!object) return;
    CallFromPesFrame(s_, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + 8)).fn, object);
    CallFromPesFrame(s_, pes_fn_14211F010, object);
  }

 private:
  PesState& s_;
  const uint64_t self_;
};

void Empty(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  Ask ask(s, s.gpr[RCX]);
  const empty::Numbers numbers;
  empty::Reset(ask, numbers);
}

}  // namespace

PES_REPLACE(14210E5F0, Empty, {s.gpr[RCX] + 0x4160, 0xC8}, {s.gpr[RCX] + 8, 4})
