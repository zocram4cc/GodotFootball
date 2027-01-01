// Between PES's match and one step of a side's line (0x14062D150, asked by 0x1406315B0): a line held further up than the man it is read from is
// drawn towards him, the more the further the ball is beyond both him and the line, and the further from the side's own box.
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr float kBallBeyondFrom = 6.5f, kBallBeyondTo = 14.0f, kBallBeyondSpan = 7.5f;  // metres
constexpr float kAheadOfBoxFrom = 2.0f, kAheadOfBoxTo = 8.0f, kPercent = 100.0f;
constexpr uint64_t kTeamPlaceOfManX = 0x4B54, kPlaceBytes = 12;  // INF: where each man is to be, along the pitch
constexpr uint64_t kLineMan = 0x14, kLineBall = 0x1C, kLineX = 0x24, kLineBytes3 = 12;  // of the lines' record

float Ramp(float value, float from, float to, float span) {
  if (from >= value) return 0.0f;
  if (value >= to) return 1.0f;
  return (value - from) / span;
}

void Step(PesState& s, uint64_t self, uint64_t lines, int64_t line) {
  const int64_t slot = At<int32_t>(lines + line * 4 + kLineMan);
  if (slot >= 11) return;
  const auto side = [&] { return At<uint32_t>(self + 0x10); };
  const int8_t forward = At<int8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side()) + kTeamForward);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side());
  const float way = float(forward);
  const float his = At<float>(team + uint64_t(slot * kPlaceBytes) + kTeamPlaceOfManX) * way;
  const uint64_t held = lines + uint64_t(line * int64_t(kLineBytes3)) + kLineX;
  if (std::fabs(his) > std::fabs(At<float>(held))) return;

  const uint32_t man = side() * 11 + uint32_t(slot);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man);
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(self) + 0x18);
  const float ball = way * At<float>(analysis + kAnalysisBall);
  const float beyond_him = Ramp(ball - way * At<float>(body + kMotionPosition), kBallBeyondFrom, kBallBeyondTo, kBallBeyondSpan);
  const float beyond_line =
      Ramp(ball - At<float>(lines + uint64_t(line * int64_t(kLineBytes3)) + kLineBall), kBallBeyondFrom, kBallBeyondTo, kBallBeyondSpan);
  const float box = At<float>(At<uint64_t>(At<uint64_t>(kMatchMain) + kMainField) + 0x18);
  const float to = kAheadOfBoxTo - box, from = -box - kAheadOfBoxFrom;
  float upfield = 0.0f;
  if (!(from >= ball)) upfield = !(ball >= to) ? (ball - from) / (to - from) : 1.0f;
  const float part = upfield * (beyond_him * beyond_line);
  At<float>(held) = part * kPercent * (his - At<float>(held)) / kPercent + At<float>(held);
}
// (self, lines, line)
void AskStep(PesState& s) {
  constexpr uint64_t kBelow = 0x58;  // one register and 80 bytes
  const uint64_t self = s.gpr[RCX], lines = s.gpr[RDX];
  const int64_t line = int32_t(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  Step(s, self, lines, line);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(14062D150, AskStep, {s.gpr[RDX] + kLineX + uint64_t(int64_t(int32_t(s.gpr[R8])) * int64_t(kLineBytes3)), 4})
