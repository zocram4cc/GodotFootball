// Between PES's match and choose.hpp. 0x1405ACA50 is (out[9], the match's AI, what holds the settings, man); the last number is left as its answer.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "choose.hpp"

#define PES_FUNCTIONS(X) X(141E5D4C0) X(1405C0F00) X(1405A0A70)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kTeamSetting = 0xA508, kFrame = 0x80;
constexpr uint32_t kRecord = 195, kThirty = 30;

class Asked : public pes::number_set::Match {
 public:
  Asked(PesState& s, uint64_t teams) : s_(s), teams_(teams) {}
  bool TeamSetToTwo(int side) override { return At<int32_t>(pes::touch::TeamOf(s_, side) + kTeamSetting) == 2; }
  bool ManHasThirty(uint32_t man) override { return CallFromPesFrame<bool>(s_, pes_fn_1405C0F00, teams_, man, kThirty); }
  bool ManSaysSo(uint32_t man) override { return CallFromPesFrame<bool>(s_, pes_fn_1405A0A70, teams_, man); }

 private:
  PesState& s_;
  const uint64_t teams_;
};

void Run(PesState& s) {
  const uint64_t out = s.gpr[RCX], teams = s.gpr[RDX], settings = s.gpr[R8], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, settings, kRecord);
  Asked match(s, teams);
  const uint32_t* set = pes::number_set::ChooseSet(match, man);
  uint32_t value = 0;
  for (int i = 0; i < pes::number_set::kNumbersInASet; ++i) {
    value = At<uint32_t>(record + set[i]);
    At<uint32_t>(out + 4 * i) = value;
  }
  s.gpr[RSP] = entry;
  s.gpr[RAX] = value;
}

}  // namespace

PES_REPLACE_ANSWERS(1405ACA50, Run, 4, {s.gpr[RCX], 0x24})
