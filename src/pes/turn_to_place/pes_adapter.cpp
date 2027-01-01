// Between PES's match and turn.hpp: 0x140593D10(-, player, place).
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "turn.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A48A10) X(140A92D40) X(141E532D0) X(140458740) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::turn_to_place;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBodyPosition = 0x55C, kMotionPhase = 0x40;  // the phase INF

bool May(PesState& s, uint32_t player, uint64_t place) {
  if (player > 21) return false;
  const uint64_t motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), player);
  if (!IsLookedAt(At<int8_t>(motion + 1))) return true;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const Vec3& there = At<Vec3>(place);
  const Vec3& me = At<Vec3>(body + kBodyPosition);
  float way = 0;
  if (!(there.z == me.z && there.x == me.x)) {
    float radians = CallFromPesFrame<float>(s, pes_fn_140A92D40, there.x - me.x, there.z - me.z);
    constexpr float kTurn = 6.2831854820251465f, kPerRadian = 57.2957763671875f;
    if (0.0f > radians) radians += kTurn;
    way = radians * kPerRadian;
  }
  constexpr float kKmhPerMetreASecond = 0.6944444f;
  const float course = CallFromPesFrame<float>(s, pes_fn_140458740, body, kKmhPerMetreASecond / CallFromPesFrame<float>(s, pes_fn_141E532D0));
  const float off = CallFromPesFrame<float>(s, pes_fn_14043A0A0, way, course);
  return MayHeadThere(off, At<uint8_t>(motion + kMotionPhase));
}

void MayHead(PesState& s) {
  const uint64_t place = s.gpr[R8];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x38;  // PES's stack at its calls
  const bool answer = May(s, player, place);
  s.gpr[RSP] += 0x38;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(140593D10, MayHead, 1, {s.gpr[R8], 12})
