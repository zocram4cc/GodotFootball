// 0x140603830 (rcx what the manager handed out, edx the man): may he make the chance run on the far post side? The ball is out wide on his side, ahead
// of him and short of the last 12 m, somebody of theirs stands before it, and nobody else of ours is placed to take it on.
// UNPROVEN: not built, not compared.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X) \
  X(140607BC0) X(140A48A10) X(140A4C720) X(140A4FEA0) X(140A63020) X(140A48A30) X(140A53DA0) X(140A4F720) X(1405A5C90)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::runs::Context;
using pes::runs::kTeamStates;
using pes::shape::AddressOf;
using pes::shape::kMatchOnPitch;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamRecords = 0x28C, kTeamRecordBytes = 0x40, kAnalysisOfMatchAi = 0x18,
                   kAnalysisBall = 0x2482C, kAnalysisLines = 0x44, kAnalysisLineBytes = 0x14, kMainMatch = 0x270, kMainPitch = 0x2AA8,
                   kPitchAcross = 0x04, kPitchHalfLength = 0x18, kPitchHalfWidth = 0x1C, kBodyPlace = 0x55C;
constexpr int32_t kChanceRun = 0x1E, kRecordKind = 0xD;  // OPEN: the word 13 of a run record
constexpr float kBallAhead_m = 8.0f, kShortOfGoal_m = 12.0f, kAcross_m = 24.0f, kTheirDeg = 60.0f, kTheirLength_m = 100.0f, kNearDeg = 90.0f,
                kNearLength_m = 10.0f, kOursDeg = 70.0f, kOursLength_m = 50.0f, kRoom_m = 9.0f;
constexpr uint64_t kStack = 0xE8;

float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }
float Pitch(uint64_t which) { return At<float>(At<uint64_t>(Main() + kMainPitch) + which); }
int OtherSide(int32_t side) { return uint32_t(side) <= 1 ? side == 0 : 0; }

bool MayRun(PesState& s, uint64_t context, uint32_t player) {
  if (!CallFromPesFrame<bool>(s, pes_fn_140607BC0, context, player)) return false;
  const Context& c = At<Context>(context);
  const uint64_t ballAt = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi) + kAnalysisBall;
  const Vec3& ball = At<Vec3>(ballAt);
  const float halfWidth = Pitch(kPitchHalfWidth);
  if (halfWidth > std::fabs(ball.z)) return false;
  const Vec3& he = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player) + kBodyPlace);
  if (std::fabs(he.z) > halfWidth) return false;
  if (Sign(he.z) != Sign(ball.z)) return false;
  const uint8_t forwardByte = At<uint8_t>(c.team + kTeamForward);
  if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, ball.x, he.x, forwardByte, kBallAhead_m)) return false;
  const float forward = float(int8_t(forwardByte));
  const float deep = Pitch(kPitchHalfLength) - kShortOfGoal_m;
  if (forward * he.x > deep) return false;
  if (std::fabs(ball.z - he.z) > kAcross_m) return false;
  if (forward * ball.x > deep) return false;

  const float heading = At<float>(c.team + kTeamHeading);
  const auto theyStand = [&](float degrees, float length) {
    return CallFromPesFrame<bool>(s, pes_fn_140A4FEA0, c.match_ai, OtherSide(c.side), ballAt, heading, degrees, length, 0.0f, 0);
  };
  if (!theyStand(kTheirDeg, kTheirLength_m) && !theyStand(kNearDeg, kNearLength_m)) return false;
  const uint32_t who = CallFromPesFrame<uint32_t>(s, pes_fn_140A63020, c.match_ai, c.side);
  if (who >= kPlayers) return false;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  for (int man = 0; man < kTeamSize; ++man) {
    const uint32_t mate = uint32_t(c.side * kTeamSize + man);
    if (mate >= kPlayers || !At<uint8_t>(match + kMatchOnPitch + mate) || mate == player || mate == who) continue;
    const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), c.side);
    if (At<int32_t>(team + kTeamStates + 4 * man) == kChanceRun) {
      const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), c.side);
      if (At<int32_t>(again + kTeamRecords + kTeamRecordBytes * man) == kRecordKind) return false;
    }
    if (CallFromPesFrame<bool>(s, pes_fn_140A53DA0, c.match_ai, mate, ballAt, heading, kOursDeg, kOursLength_m, 0.0f)) return false;
  }

  const float line = At<float>(At<uint64_t>(c.match_ai + kAnalysisOfMatchAi) + kAnalysisLines + kAnalysisLineBytes * OtherSide(c.side));
  const float across = Pitch(kPitchAcross);
  Vec3 post{line, 0.0f, Sign(ball.z) * across};
  const uint32_t his = player < kPlayers ? player % kTeamSize : 0;
  const uint32_t mask = 1u << his | 1u << (who % kTeamSize);
  if (CallFromPesFrame<bool>(s, pes_fn_140A4F720, c.match_ai, AddressOf(post), c.side, kRoom_m, 0, uint16_t(mask))) return false;
  return CallFromPesFrame<bool>(s, pes_fn_1405A5C90, c.match_ai, c.side);
}

void FarSide(PesState& s) {
  const uint64_t context = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = MayRun(s, context, player);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140603830, FarSide, 1)
