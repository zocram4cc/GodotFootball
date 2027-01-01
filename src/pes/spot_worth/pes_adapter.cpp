// PES's 0x14059A1F0: (the match's AI, a man, a spot) -> worth in xmm0. The points stay in PES's own list on the stack, as its callees take them.
#include <bit>
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "worth.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140599D90) X(140A4C750) X(140591AB0) X(140A48A10) X(1415A1780) X(140A92D40) X(140A4E720) X(14059B630)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::spot_worth;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainPitch = 0x2AA8, kGoalHalfWidth = 0x08, kBoxDepth = 0x18, kBoxHalfWidth = 0x1C;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kBall = 0x2482C, kDirection = 0x254, kBodyPlace = 0x55C;
constexpr uint64_t kBaseAt = 0x40, kAsideAt = 0x60, kListAt = 0x80;  // in the function's frame; the list: a count, then points

float WorthOf(PesState& s, uint64_t match_ai, uint32_t man, uint64_t spot) {
  const int group = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), group);
  const float direction = float(At<int8_t>(team + kDirection)), step = direction * kStep;
  const float start = CallFromPesFrame<float>(s, pes_fn_140599D90, match_ai, group);
  const uint64_t base_at = s.gpr[RSP] + kBaseAt, aside_at = s.gpr[RSP] + kAsideAt, list = s.gpr[RSP] + kListAt;
  Vec3& base = At<Vec3>(base_at);
  base = Vec3{start + step, 0.0f, At<float>(spot + 8)};
  const auto on_pitch = [&](uint64_t point) { return CallFromPesFrame<bool>(s, pes_fn_140A4C750, match_ai, point); };
  if (!on_pitch(base_at)) return 0.0f;
  CallFromPesFrame(s, pes_fn_140591AB0, list);
  const auto append = [&](const Vec3& point) {
    const uint32_t n = At<uint32_t>(list);
    At<uint32_t>(list) = n + 1;
    At<Vec3>(list + 4 + 12 * uint64_t(n)) = point;
  };
  for (int k = 0; k < kSteps; ++k) {
    append(base);
    for (int which = 0; which < 2; ++which) {
      At<Vec3>(aside_at) = Vec3{base.x, base.y, (which == 0 ? 1.0f : -1.0f) * kAside + base.z};
      if (on_pitch(aside_at)) append(At<Vec3>(aside_at));
    }
    base.x = base.x + step;
    if (!on_pitch(base_at)) break;
  }
  if (At<uint32_t>(list) == 0) return 0.0f;

  const uint64_t analysis = At<uint64_t>(match_ai + kAnalysisOfMatchAi);
  const uint64_t pitch = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch);
  const float box_depth = At<float>(pitch + kBoxDepth), goal_wide = At<float>(pitch + kGoalHalfWidth), box_wide = At<float>(pitch + kBoxHalfWidth);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man);
  const float weight = PlaceWeight(direction * At<float>(analysis + kBall), box_depth);
  const float rest = kMost - weight;
  float best = 0.0f;
  for (uint32_t i = 0; i < At<uint32_t>(list); ++i) {
    const uint64_t point_at = list + 4 + 12 * uint64_t(i);
    const Vec3 point = At<Vec3>(point_at), ball = At<Vec3>(analysis + kBall);
    const float wide = std::fabs(point.z);
    float score = Central(wide, goal_wide, box_wide) * weight + rest + 0.0f;
    const float dz = ball.z - point.z, dx = ball.x - point.x;
    score = score * ByBallDistance(CallFromPesFrame<float>(s, pes_fn_1415A1780, dz * dz + dx * dx));
    score = InBox(score, wide, point.x * direction, goal_wide, box_wide, box_depth);
    const Vec3 place = At<Vec3>(body + kBodyPlace);
    float bearing = 0.0f;
    if (point.z != place.z || point.x != place.x) {
      bearing = CallFromPesFrame<float>(s, pes_fn_140A92D40, point.x - place.x, point.z - place.z);
      if (0.0f > bearing) bearing += 6.28318548f;
      bearing *= 57.2957764f;
    }
    if (!CallFromPesFrame<bool>(s, pes_fn_140A4E720, match_ai, man, bearing, kProbeLength, kProbeWidth, 0, 0, 0.0f)) score += kBonus;
    const float held = Held(score);
    const float value = CallFromPesFrame<float>(s, pes_fn_14059B630, match_ai, man, point_at) * held;
    if (value > best) best = value;
  }
  return best;
}

void SpotWorth(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX], spot = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x218;
  const float worth = WorthOf(s, match_ai, man, spot);
  s.gpr[RSP] += 0x218;
  s.xmm[0][0] = std::bit_cast<uint32_t>(worth);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(14059A1F0, SpotWorth)
