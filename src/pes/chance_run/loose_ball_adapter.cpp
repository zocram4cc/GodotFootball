// PES's 0x140602B20: (the run's context, a man, where his run would go) -> yes or no.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../vectors.hpp"
#include "loose_ball.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A3E190) X(141E532E0) X(140A627E0) X(140A6CBD0) X(140439EF0) X(14043A0A0) X(1405969B0) X(140A4C720) X(140A48A10)    \
  X(140603370) X(140602F20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::chance_run;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kOnPitch = 0x1748, kClock = 0x1198;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0, kBall = 0x2482C, kTheirLine = 0x40, kLineBytes = 0x14;
constexpr uint64_t kEventKind = 0x00, kEventFrame = 0x10, kEventPath = 0x50, kForward = 0x250, kDirection = 0x254, kBodyPlace = 0x55C;
constexpr uint64_t kOtherOutAt = 0x20, kGoesAt = 0x30;

bool Fits(PesState& s, uint64_t context, uint32_t man, uint64_t out) {
  return CallFromPesFrame<bool>(s, pes_fn_140603370, context, man, out) || CallFromPesFrame<bool>(s, pes_fn_140602F20, context, man, out);
}

bool RunsOnto(PesState& s, uint64_t context, uint32_t man, uint64_t out) {
  const pes::runs::Context& c = At<pes::runs::Context>(context);
  const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side);
  const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(c.match_ai + kEventsOfMatchAi), 0);
  if (uint32_t(At<int32_t>(event + kEventKind) - 1) > 1) return false;  // the two kinds of event of a ball played (OPEN their names)
  const int32_t since = At<int32_t>(At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules) + kClock) - At<int32_t>(event + kEventFrame);
  const int32_t frames = int32_t(std::fabs(float(since)));
  if (frames > CallFromPesFrame<int32_t>(s, pes_fn_141E532E0)) return false;
  if (CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, c.match_ai, 0) <= 21) return false;

  const float forward = At<float>(team + kForward);
  const uint64_t goes = s.gpr[RSP] + kGoesAt;
  CallFromPesFrame(s, pes_fn_140A6CBD0, event + kEventPath, goes);
  const uint64_t analysis = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi), ball = analysis + kBall;
  const float to_ball = CallFromPesFrame<float>(s, pes_fn_140439EF0, goes, ball);
  if (std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, forward, to_ball)) > kTowardsGoal_deg) return false;
  const uint32_t from = CallFromPesFrame<uint32_t>(s, pes_fn_1405969B0, c.match_ai, side);
  if (from > 21) return false;
  const int other = side ^ 1;
  if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, At<float>(analysis + kTheirLine + kLineBytes * other), At<float>(ball),
                              At<uint8_t>(team + kDirection), 0.0f))
    return false;
  const auto body_of = [&](uint32_t who) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), who) + kBodyPlace; };
  const uint64_t from_at = body_of(from), mine = body_of(man);
  if (!OnBallsSideInside(At<Vec3>(mine).z, At<Vec3>(from_at).z, At<float>(ball + 8))) return false;
  if (!Fits(s, context, man, out)) return false;

  const auto away = [&](uint64_t place) {
    const Vec3 p = At<Vec3>(place), b = At<Vec3>(ball);
    return (p.z - b.z) * (p.z - b.z) + (p.x - b.x) * (p.x - b.x);
  };
  const float nearest = away(mine);
  At<Vec3>(s.gpr[RSP] + kOtherOutAt) = Vec3{0.0f, 0.0f, 0.0f};
  for (int k = 0; k < 11; ++k) {
    const uint32_t mate = uint32_t(side * 11 + k);
    if (mate == man || mate > 21) continue;
    if (At<uint8_t>(At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules) + kOnPitch + mate) == 0) continue;
    const uint64_t his = body_of(mate);
    if (!OnBallsSideInside(At<Vec3>(his).z, At<Vec3>(from_at).z, At<float>(ball + 8))) continue;
    if (!Fits(s, context, mate, s.gpr[RSP] + kOtherOutAt)) continue;
    if (nearest > away(his)) return false;
  }
  return true;
}

void RunsOntoTheBall(PesState& s) {
  const uint64_t context = s.gpr[RCX], out = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0xB8;
  const bool yes = RunsOnto(s, context, man, out);
  s.gpr[RSP] += 0xB8;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140602B20, RunsOntoTheBall, 1)
