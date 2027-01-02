// Between PES and tick.hpp. 0x14050C3E0 is (the object) and answers nothing.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "tick.hpp"

#define PES_FUNCTIONS(X) X(14050D610) X(14050B490) X(14050B9B0) X(14050EEE0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RSP = 4 };
constexpr uint64_t kPlayState = 0x1168;
constexpr uint64_t kFrame = 0x28;  // PES's own room below its caller

class Asked : public pes::object_tick::Match {
 public:
  Asked(PesState& s, uint64_t object) : s_(s), object_(object) {}
  void First() override { CallFromPesFrame<void>(s_, pes_fn_14050D610, object_); }
  int PlayState() override { return At<int32_t>(pes::touch::Match() + kPlayState); }
  void Rule50B490() override { CallFromPesFrame<void>(s_, pes_fn_14050B490, object_); }
  bool Rule50B9B0() override { return CallFromPesFrame<bool>(s_, pes_fn_14050B9B0, object_); }
  void Rule50EEE0() override { CallFromPesFrame<void>(s_, pes_fn_14050EEE0, object_); }

 private:
  PesState& s_;
  const uint64_t object_;
};

void Run(PesState& s) {
  const uint64_t object = s.gpr[RCX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, object);
  pes::object_tick::Step(match, At<pes::object_tick::Object>(object));
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(14050C3E0, Run, {s.gpr[RCX] + 0xD0, 16}, {pes::At<uint64_t>(s.gpr[RCX] + 0x3C0) + 0x6C, 16})
