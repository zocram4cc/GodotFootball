// Is the place on this man's side, with the goal not in front of him (0x14211FBF0, asked by 0x142121920). It only answers. UNPROVEN.
#include <cmath>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                               \
  X(140A48A10) X(14063E960) X(1406996C0) X(140439EF0) X(140481B00) X(140474C40) X(14063D8A0) X(1405AEF10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;

enum Register { RAX = 0, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kMain = 0x1436F3DC8;

uint64_t Address(const void* it) { return reinterpret_cast<uint64_t>(it); }

bool Asked(PesState& s, uint64_t context, uint64_t from, uint64_t point, uint32_t man) {
  const pes::kick_side::Numbers n;
  const uint64_t pitch = At<uint64_t>(At<uint64_t>(kMain) + 0x2AA8);
  const uint64_t motion = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMain), man);
  const uint32_t mode = At<uint32_t>(At<uint64_t>(context + 0x38) + 0xA0);
  if (mode != 2 && mode != 3 && !pes::CallFromPesFrame<bool>(s, pes_fn_14063E960, At<uint64_t>(context + 8), man, n.needs)) return false;
  if (At<uint8_t>(At<uint64_t>(context + 0x20) + 0x6C) == 0) return false;
  if (!pes::CallFromPesFrame<bool>(s, pes_fn_1406996C0, At<uint64_t>(context + 0x28) + 2508)) return false;
  if ((At<uint32_t>(At<uint64_t>(context + 0x28) + 0xB38) & n.bits) == 0) return false;

  const float bearing = pes::CallFromPesFrame<float>(s, pes_fn_140439EF0, motion + 0x55C, point);
  const uint64_t body = At<uint64_t>(context + 0x20);
  if (pes::CallFromPesFrame<float>(s, pes_fn_140481B00, body + 0x38, bearing) > n.most_apart_deg) return false;

  // The two posts of the goal the side's sign names
  const float sign = At<float>(At<uint64_t>(context) + 0x14);
  const float line = sign * At<float>(pitch), half_goal = At<float>(pitch + 0x14);
  const float one[3] = {line, 0.0f, half_goal * (0.0f > sign ? -1.0f : 1.0f)};
  const float other[3] = {line, 0.0f, half_goal * (0.0f > -sign ? -1.0f : 1.0f)};
  float turned[4];
  const auto turn_to = [&](uint64_t where, uint64_t to) {
    return At<float>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, where, Address(turned), to));
  };
  const float to_one = turn_to(body + 0x40, Address(one));
  const float to_other = turn_to(At<uint64_t>(context + 0x20) + 0x40, Address(other));
  const float heading = At<float>(At<uint64_t>(context + 0x20) + 0x38);
  if (!pes::kick_side::Outside(heading, to_one, to_other)) return false;

  const uint8_t his = pes::CallFromPesFrame<uint8_t>(s, pes_fn_14063D8A0, At<uint64_t>(context + 8), man, n.side_of_his);
  const uint64_t to_place = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, from, Address(turned), point);
  const float turn = pes::CallFromPesFrame<float>(s, pes_fn_1405AEF10, At<uint64_t>(context + 0x20) + 0x38, to_place);
  if (pes::CallFromPesFrame<uint8_t>(s, pes_fn_14063D8A0, At<uint64_t>(context + 8), man, n.either) == n.either_at) return true;
  return pes::kick_side::OnHisSide(turn, his);
}

// (?, context, from, point, man) -> whether it is
void KickSide(PesState& s) {
  constexpr uint64_t kBelow = 0x78;  // three registers and 0x60 bytes
  const uint64_t context = s.gpr[RDX], from = s.gpr[R8], point = s.gpr[R9];
  const uint32_t man = uint32_t(s.rd(s.gpr[RSP] + 0x28, 4));
  s.gpr[RSP] -= kBelow;
  const bool asked = Asked(s, context, from, point, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = asked;
}

}  // namespace

PES_REPLACE_ANSWERS(14211FBF0, KickSide, 1)
