// PES's 0x14059F9B0: (the match's AI, a man, where to write, which side of the ball's man: +1, -1 or about 0 for his own) -> the place of a run
// already decided on: level with the line 0x140599D90 gives, 12 m across from the man he plays off. A man under concept 16 plays off the side's
// other such man who is doing action 0x22; another off the man with the ball, half a second on; with neither, the ball.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A627E0) X(141E532D0) X(140599D90) X(140A544D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kMainPitch = 0x2AA8, kOnPitch = 0x1748, kAnalysisOfMatchAi = 0x18,
                   kBall = 0x2482C, kTeamStates = 0xA2A0, kConcept = 0xB748, kBodyPlace = 0x55C, kBodyStepZ = 0x57C;
constexpr uint32_t kPaired = 0x10, kSetOff = 0x22, kNobody = 255;
constexpr float kAcross_m = 12.0f, kAhead_s = 0.5f, kOwnSideBelow = 0.9f, kHeld = -1.0f;  // margins of 0x140A544D0

void Place(PesState& s, uint64_t match_ai, uint32_t man, uint64_t out, float side) {
  const int group = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  const auto body_of = [&](uint32_t who) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), who); };
  const uint64_t body = body_of(man);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), group);
  const uint64_t ball_z = At<uint64_t>(match_ai + kAnalysisOfMatchAi) + kBall + 8;
  float z = 0.0f;
  const int slot = man <= 21 ? int(man % 11) : 0;
  if (At<uint32_t>(team + kConcept + 4 * slot) == kPaired) {
    const uint64_t rules = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules);
    uint32_t other = kNobody;
    for (int k = 0; k < 11; ++k) {
      const uint32_t p = uint32_t(group * 11 + k);
      if (p > 21 || At<uint8_t>(rules + kOnPitch + p) == 0 || p == man) continue;
      if (At<uint32_t>(team + kConcept + 4 * k) == kPaired && At<uint32_t>(team + kTeamStates + 4 * k) == kSetOff) other = p;
    }
    z = At<float>(other <= 21 ? body_of(other) + kBodyPlace + 8 : ball_z);
  } else {
    const uint32_t holder = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, match_ai, 0);
    if (holder <= 21) {
      const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
      const float frames = float(uint32_t(int64_t(fps * kAhead_s + 0.5f)));
      const uint64_t his = body_of(holder);
      z = frames * At<float>(his + kBodyStepZ) + At<float>(his + kBodyPlace + 8);
    } else {
      z = At<float>(ball_z);
    }
  }
  const float x = CallFromPesFrame<float>(s, pes_fn_140599D90, match_ai, group);
  if (kOwnSideBelow > std::fabs(side)) side = 0.0f > z - At<float>(body + kBodyPlace + 8) ? -1.0f : 1.0f;
  At<Vec3>(out) = Vec3{x, 0.0f, side * kAcross_m + z};
}

void PlainPlace(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX], out = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const float side = s.x_f32(3);
  s.gpr[RSP] -= 0x78;
  Place(s, match_ai, man, out, side);
  s.gpr[RSP] += 0x78;
  // PES ends by jumping there, in the caller's place.
  s.gpr[RSP] += 8;
  CallFromPesFrame(s, pes_fn_140A544D0, At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch), out, kHeld, kHeld);
  s.gpr[RSP] -= 8;
}

}  // namespace

PES_REPLACE(14059F9B0, PlainPlace, {s.gpr[8], 12})
