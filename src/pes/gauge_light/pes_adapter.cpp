// Between PES and gauge.hpp.
#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "gauge.hpp"

#define PES_FUNCTIONS(X) X(141AF70F0) X(141AF2980) X(1406F8BC0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::gauge_light;
using pes::At;

enum Register { RCX = 1, RSP = 4 };
constexpr uint64_t kInner = 0xAB8, kWidget = 0xA08, kTable = 0xB8;

struct GaugeInPes : Questions {
  PesState& s;
  const uint64_t object;
  GaugeInPes(PesState& state, uint64_t o) : s(state), object(o) {}
  uint64_t Method(uint64_t slot) {
    const uint64_t inner = object + kInner;
    return pes::CallFromPesFrame<uint64_t>(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(inner) + slot)).fn, inner);
  }
  int Shown() override { return int(uint32_t(Method(8))); }
  float Value() override {
    const uint64_t table = At<uint64_t>(Method(0) + kTable);
    int32_t at = int32_t(uint32_t(Method(8)));
    if (at >= Numbers{}.entries) at = 0;
    return At<float>(table + 4 * int64_t(at));
  }
  void Hand(float value) override { pes::CallFromPesFrame(s, pes_fn_141AF70F0, At<uint64_t>(object + kWidget), value); }
  void Flag(bool on) override { pes::CallFromPesFrame(s, pes_fn_141AF2980, At<uint64_t>(object + kWidget), uint8_t(on)); }
  void Rest() override { pes::CallFromPesFrame(s, pes_fn_1406F8BC0, object); }
};

void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // one register and 0x30 bytes
  const uint64_t object = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  GaugeInPes questions(s, object);
  Update(questions, Numbers{});
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE_ORDERS(1406F8B20, Ask)
