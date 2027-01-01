// 0x1405A7840 (rcx the match's AI, edx the man, r8 a place, r9b a level, fifth and sixth two flags): is the man as good as at the place already, level
// with the box and near the ball? Only below level 100, with the fifth flag and without the sixth. UNPROVEN: not built, not compared.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_140A4C9A0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kMainPitch = 0x2AA8, kPitchBox = 0x14, kBodyPlace = 0x55C;
constexpr uint8_t kLevelLimit = 100;
constexpr float kAtThePlace_squared = 42.25f, kShadow_m = -5.5f, kBoxSlack_m = 4.0f, kNearBall_squared = 289.0f;
constexpr uint64_t kStack = 0x28;

bool Close(PesState& s, uint64_t matchAi, uint32_t player, uint64_t place, uint8_t level, uint8_t wanted, uint8_t barred) {
  if (level >= kLevelLimit || !wanted || barred) return false;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const Vec3& he = At<Vec3>(body + kBodyPlace);
  const Vec3& there = At<Vec3>(place);
  const float dz = he.z - there.z, dx = he.x - there.x;
  if (dz * dz + dx * dx > kAtThePlace_squared) return false;
  if (!CallFromPesFrame<bool>(s, pes_fn_140A4C9A0, matchAi, player, kShadow_m)) return false;
  const float z = he.z;
  if (std::fabs(z) >= At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchBox) + kBoxSlack_m) return false;
  const Vec3& ball = At<Vec3>(At<uint64_t>(matchAi + kAnalysisOfMatchAi) + kAnalysisBall);
  const float across = z - ball.z, along = he.x - ball.x;
  return !(across * across + along * along >= kNearBall_squared);
}

void TargetClose(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX], place = s.gpr[R8], entry = s.gpr[RSP];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const uint8_t level = uint8_t(s.gpr[R9]), wanted = At<uint8_t>(entry + 0x28), barred = At<uint8_t>(entry + 0x30);
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = Close(s, matchAi, player, place, level, wanted, barred);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A7840, TargetClose, 1)
