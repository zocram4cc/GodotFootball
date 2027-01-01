// Between PES's match and edges.hpp: 0x1405BBE60(-, object, man, -, point). The object's fields: names OPEN.
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "edges.hpp"

#define PES_FUNCTIONS(X) X(140439E50) X(1404583B0) X(140A48A30) X(140A48A10) X(140A90D80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::between_the_edges;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kOff = 0x4C, kFrom = 0x64, kEdgeOne = 0x94, kEdgeOther = 0x98, kFacing = 0x48, kFacingTo = 0x44, kLineEnd = 0x1C;
constexpr uint64_t kManPlayer = 0x04, kManPoint = 0x08, kBodyPosition = 0x55C;

bool Is(PesState& s, uint64_t object, uint64_t man, uint64_t point) {
  const uint64_t base = s.gpr[RSP];  // PES's stack at its calls
  const uint64_t bearing_at = base + 0x58, cross_at = base + 0x30;
  if (At<uint8_t>(object + kOff) != 0) return false;
  const int32_t player = At<int32_t>(man + kManPlayer);
  CallFromPesFrame(s, pes_fn_140439E50, bearing_at, object + kFrom, point);
  const float one = From(At<float>(object + kEdgeOne), At<float>(bearing_at));
  const float other = From(At<float>(object + kEdgeOther), At<float>(bearing_at));
  if (!IsBetween(one, other)) return false;
  if (CallFromPesFrame<float>(s, pes_fn_1404583B0, object + kFacing, object + kFacingTo) > kPes.faces) return false;
  const int side = (player >= 11 && player < 22) ? 1 : 0;
  if (CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side) == 0) return true;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  At<uint64_t>(cross_at) = 0;
  At<uint32_t>(cross_at + 8) = 0;
  return !CallFromPesFrame<bool>(s, pes_fn_140A90D80, cross_at, man + kManPoint, object + kLineEnd, body + kBodyPosition, object + kFrom);
}

void IsInTheGap(PesState& s) {
  const uint64_t object = s.gpr[RDX], man = s.gpr[R8], point = At<uint64_t>(s.gpr[RSP] + 0x28);
  s.gpr[RSP] -= 0x48;
  const bool answer = Is(s, object, man, point);
  s.gpr[RSP] += 0x48;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(1405BBE60, IsInTheGap, 1, {s.gpr[RDX], 0xA0})
