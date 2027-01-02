// 0x1405A2540 (team, order) and 0x1405A4790 (_, order, _, flag, and on the stack a byte) as PES calls them.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "kinds.hpp"

namespace {

using pes::At;
enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R9 = 9 };
constexpr uint64_t kTeamOrders = 0xA2A0;

void HasThePair(PesState& s) {
  const pes::order_kinds::Numbers numbers;
  s.gpr[RAX] = pes::order_kinds::AManHasTheOrder(&At<int32_t>(s.gpr[RCX] + kTeamOrders), int(uint32_t(s.gpr[RDX])), numbers);
}

void OrderIsARun(PesState& s) {
  s.gpr[RAX] = pes::order_kinds::IsARun(int(uint32_t(s.gpr[RDX])), uint8_t(s.gpr[R9]) != 0, At<uint8_t>(s.gpr[RSP] + 0x28));
}

}  // namespace

PES_REPLACE_ANSWERS(1405A2540, HasThePair, 1)
PES_REPLACE_ANSWERS(1405A4790, OrderIsARun, 1)
