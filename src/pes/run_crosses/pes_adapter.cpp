// Between PES's match and the question whether a way from `man` crosses the run of a team-mate level with him or ahead (0x1405A2190, asked by
// 0x140664EE0): the first 8 m of both, each turned 20 degrees.
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A30) X(140A48A10) X(1405A4830) X(140A76240) X(140A92D40) X(14043A0A0) X(140A8F7C0) X(140A90D80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;
using pes::run_crosses::kPes;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr float kTurn = 6.2831854820251465f, kDegreesPerRadian = 57.2957763671875f;
constexpr uint64_t kAnalysisDirections = 0x23F7C;

template <typename T>
uint64_t AddressOf(T& object) {
  return reinterpret_cast<uint64_t>(&object);
}

float Wrapped(float degrees) {
  if (0.0f <= degrees) {
    if (!(degrees < 360.0f)) degrees -= 360.0f;
  } else {
    degrees += 360.0f;
  }
  return degrees;
}

bool CrossesARun(PesState& s, uint64_t self, int32_t man, float way) {
  const auto main = [] { return At<uint64_t>(kMatchMain); };
  const uint64_t match = At<uint64_t>(main() + kMainMatch);
  const uint32_t side = man >= 11 && man < 22;
  const float heading = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, main(), side) + kTeamAttackHeading);
  const float forward = float(At<int8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, main(), side) + kTeamForward));
  const uint64_t from = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), man) + kMotionPosition;
  const float level = forward * At<float>(from);

  for (uint32_t k = 0; k < 11; ++k) {
    const uint32_t mate = side * 11 + k;
    if (mate > 21 || At<uint8_t>(match + kMatchOnThePitch + mate) == 0 || mate == uint32_t(man)) continue;
    if (!CallFromPesFrame<bool>(s, pes_fn_1405A4830, self, mate, 0, 1)) continue;
    float mine = Wrapped(way);

    const uint64_t at = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), mate) + kMotionPosition;
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), mate);
    const uint64_t to = CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, body);
    const float to_x = At<float>(to), to_z = At<float>(to + 8), x = At<float>(at), z = At<float>(at + 8);
    float his = 0.0f;
    if (!(to_z == z && to_x == x)) {
      his = CallFromPesFrame<float>(s, pes_fn_140A92D40, to_x - x, to_z - z);
      if (0.0f > his) his += kTurn;
      his *= kDegreesPerRadian;
    }
    if (level > forward * At<float>(at)) continue;
    his = Wrapped(his);

    const float between = At<float>(At<uint64_t>(self + 0x18) + uint64_t(int64_t(int32_t(mate)) * 22 + man) * 4 + kAnalysisDirections);
    const float side_of = CallFromPesFrame<float>(s, pes_fn_14043A0A0, heading, between);
    const float turn = (0.0f > side_of ? -1.0f : 1.0f) * kPes.apart_deg;  // PES: +1 for a value that is no number
    mine = Wrapped(mine - turn);
    his = Wrapped(his + turn);

    Vec3 my_end = At<const Vec3>(from);
    CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(my_end), AddressOf(mine), kPes.ahead_m);
    Vec3 his_end = At<const Vec3>(at);
    CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(his_end), AddressOf(his), kPes.ahead_m);
    Vec3 where{};
    if (CallFromPesFrame<bool>(s, pes_fn_140A90D80, AddressOf(where), from, AddressOf(my_end), at, AddressOf(his_end))) return true;
  }
  return false;
}
// (self, man, way)
void AskCrossesARun(PesState& s) {
  constexpr uint64_t kBelow = 0x148;  // seven registers and 272 bytes
  const uint64_t self = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  const float way = s.x_f32(2);
  s.gpr[RSP] -= kBelow;
  const bool crosses = CrossesARun(s, self, man, way);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = crosses;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A2190, AskCrossesARun, 1)
