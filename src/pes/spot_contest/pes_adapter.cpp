// PES's 0x140594470: (the match's AI, a limit record, a man, a spot, two yes-or-no to write). Points 0, 3.5, ... 14 m on from the spot, in the
// direction from the man to it: for each, is there an opponent (not the keeper) within 65 degrees of the way from the ball who gets to it. The
// first flag stays 1 only while at every point one gets there by the record's margin; the second is cleared when at a point nobody gets there at
// all. Nothing else is answered.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "contest.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A92D40) X(140A8F7C0) X(14043A0A0) X(14069CD40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::spot_contest;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainPitch = 0x2AA8, kMainRules = 0x270, kOnPitch = 0x1748;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kBall = 0x2482C, kDirection = 0x254, kRoles = 0x4C00, kBodyPlace = 0x55C, kRecordMargin = 0x0C;
constexpr uint64_t kAngleAt = 0x30, kSpeedAt = 0x34, kPointAt = 0x48;

void Contest(PesState& s, uint64_t match_ai, uint64_t record, uint32_t man, uint64_t spot, uint64_t every, uint64_t any) {
  At<uint8_t>(every) = 1;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man) + kBodyPlace;
  const uint64_t ball = At<uint64_t>(match_ai + kAnalysisOfMatchAi) + kBall;
  const Vec3 at = At<Vec3>(body), to = At<Vec3>(spot);
  const float towards_ball = 0.0f > At<float>(ball + 8) - at.z ? -1.0f : 1.0f;
  const float towards_spot = 0.0f > to.z - at.z ? -1.0f : 1.0f;
  const uint8_t same_way = towards_ball == towards_spot;

  const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  const int other = side ^ 1;
  const auto degrees = [&](float dx, float dz) {
    float angle = CallFromPesFrame<float>(s, pes_fn_140A92D40, dx, dz);
    if (0.0f > angle) angle += 6.28318548f;
    return angle * 57.2957764f;
  };
  float on = 0.0f;
  if (to.z != at.z || to.x != at.x) on = degrees(to.x - at.x, to.z - at.z);
  const float half_length = At<float>(At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch));
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side);
  const float direction = float(At<int8_t>(team + kDirection));
  const uint64_t rules = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules);

  for (int k = 0; k < kPoints; ++k) {
    const uint64_t point_at = s.gpr[RSP] + kPointAt, angle_at = s.gpr[RSP] + kAngleAt, speed_at = s.gpr[RSP] + kSpeedAt;
    At<Vec3>(point_at) = At<Vec3>(spot);
    At<float>(angle_at) = 0.0f > on ? on + 360.0f : on >= 360.0f ? on - 360.0f : on;
    CallFromPesFrame(s, pes_fn_140A8F7C0, point_at, angle_at, float(k) * kPointStep);
    const Vec3 point = At<Vec3>(point_at);
    if (direction * point.x > half_length) return;
    float from_ball = 0.0f;
    {
      const Vec3 b = At<Vec3>(ball);
      if (point.z != b.z || point.x != b.x) from_ball = degrees(point.x - b.x, point.z - b.z);
    }
    bool somebody = false, by_the_margin = false;
    for (int n = 0; n < 11 && !by_the_margin; ++n) {
      const int player = other * 11 + n;
      if (player > 21 || At<uint8_t>(rules + kOnPitch + player) == 0) continue;
      const uint64_t theirs = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), other);
      if (At<int32_t>(theirs + kRoles + 4 * n) == 0) continue;
      const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), uint32_t(player));
      const Vec3 b = At<Vec3>(ball), place = At<Vec3>(his + kBodyPlace);
      float bearing = 0.0f;
      if (place.z != b.z || place.x != b.x) bearing = degrees(place.x - b.x, place.z - b.z);
      if (std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, from_ball, bearing)) > kCone) continue;
      At<float>(speed_at) = kBallSpeed;
      const float by = CallFromPesFrame<float>(s, pes_fn_14069CD40, ball, point_at, body, his + kBodyPlace, speed_at, same_way);
      if (by >= 0.0f) somebody = true;
      by_the_margin = by >= At<float>(record + kRecordMargin);
    }
    if (by_the_margin) continue;
    At<uint8_t>(every) = 0;
    if (!somebody) {
      At<uint8_t>(any) = 0;
      return;
    }
  }
}

void SpotContest(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX], record = s.gpr[RDX], spot = s.gpr[R9];
  const uint32_t man = uint32_t(s.gpr[R8]);
  const uint64_t every = At<uint64_t>(s.gpr[RSP] + 0x28), any = At<uint64_t>(s.gpr[RSP] + 0x30);
  s.gpr[RSP] -= 0x148;
  Contest(s, match_ai, record, man, spot, every, any);
  s.gpr[RSP] += 0x148;
}

}  // namespace

PES_REPLACE(140594470, SpotContest, {pes::At<uint64_t>(s.gpr[4] + 0x28), 1}, {pes::At<uint64_t>(s.gpr[4] + 0x30), 1})
