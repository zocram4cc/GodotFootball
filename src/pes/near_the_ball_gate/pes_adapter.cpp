// Between PES's match and rules.hpp (0x140595AB0): (the match's AI, the man, -, a number in xmm3) -> whether the gate is open.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A50250) X(140A489D0) X(140A64030) X(140A3E840) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::Main;
using pes::touch::Vec3;
using namespace pes::near_the_ball_gate;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x58;  // PES's stack below its caller's
constexpr uint64_t kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;

bool IsOpen(PesState& s, uint64_t teams, uint32_t man, float value) {
  const Numbers& n = kPes;
  const int side = man >= 11 && man < 22;
  const auto count = [&](uint32_t which) { return CallFromPesFrame<int32_t>(s, pes_fn_140A50250, teams, side, which); };
  const int first = count(0);
  if (first <= 0) return true;
  const int second = count(1);
  if (second > 0) return true;
  if (IsOpenByTheCounts(first, second, count(2))) return true;

  const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), side);
  const bool checked = CallFromPesFrame<bool>(s, pes_fn_140A64030, man, 0, record, pes::touch::TeamOf(s, side));
  if (value > (checked ? n.value_most_checked : n.value_most)) return true;
  const uint32_t age = CallFromPesFrame<uint32_t>(s, pes_fn_140A3E840, At<uint64_t>(teams + pes::touch::kTeamsEvents), 0);
  if (age > uint32_t(int64_t(CallFromPesFrame<float>(s, pes_fn_141E532D0) * n.event_age_s + 0.5f))) return true;

  const float forward = At<int8_t>(pes::touch::TeamOf(s, side) + pes::touch::kTeamForward);
  const Vec3& at = pes::touch::MotionOf(s, man).at;
  const Vec3& ball = At<Vec3>(At<uint64_t>(teams + pes::touch::kTeamsAnalysis) + pes::touch::kAnalysisBall);
  const float x = at.x - ball.x, z = at.z - ball.z;
  if (IsNearTheBall(forward, at.x, ball.x, z * z + x * x, checked)) return true;
  const uint64_t field = At<uint64_t>(Main() + pes::touch::kMainField);
  return IsTheBallInTheBox(forward, ball.x, ball.z, At<float>(field + kFieldBoxLine), At<float>(field + kFieldBoxHalfWidth));
}

void AskedTheGate(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const float value = s.x_f32(3);
  s.gpr[RSP] = entry - kFrame;
  const bool open = IsOpen(s, teams, man, value);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = open;
}

}  // namespace

PES_REPLACE_ANSWERS(140595AB0, AskedTheGate, 1)
