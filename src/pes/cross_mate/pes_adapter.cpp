// PES's 0x142125BB0: (the carrier's thought, whether the lane is looked at) -> the man, 255 for none.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "mate.hpp"

#define PES_FUNCTIONS(X) X(142123750) X(14063D8A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kThoughtMan = 0x00, kThoughtTeams = 0x08;  // a pointer to the carrier's number; what the abilities are asked of

void CrossMate(PesState& s) {
  const uint64_t thought = s.gpr[RCX];
  const uint8_t lane = uint8_t(s.gpr[RDX]);
  const int carrier = At<int32_t>(At<uint64_t>(thought + kThoughtMan));
  const uint64_t teams = At<uint64_t>(thought + kThoughtTeams);
  s.gpr[RSP] -= 0x48;
  const uint32_t mate = pes::cross_mate::BestOfThoseWhoFit(
      carrier, [&](uint32_t man) { return CallFromPesFrame<bool>(s, pes_fn_142123750, man, thought, lane); },
      [&](uint32_t man) { return CallFromPesFrame<uint8_t>(s, pes_fn_14063D8A0, teams, man, pes::cross_mate::kAbility); });
  s.gpr[RSP] += 0x48;
  s.gpr[RAX] = mate;
}

}  // namespace

PES_REPLACE_ANSWERS(142125BB0, CrossMate, 4)
