// PES's 0x1405A9050: (the match's AI, a man) -> yes or no.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "along.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A62850) X(140A48A10) X(140A53DA0) X(140A76240) X(140A92D40) X(14043A0A0) X(141E532D0) X(140A6C6D0) X(1415A1780)    \
  X(140439EF0) X(140458740)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::marker_goes_along;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kForward = 0x250, kBodyFacing = 0x554, kBodyPlace = 0x55C;
constexpr uint64_t kVelocityAt = 0x40;

bool GoesAlong(PesState& s, uint64_t match_ai, uint32_t man) {
  const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side);
  const uint32_t marker = CallFromPesFrame<uint32_t>(s, pes_fn_140A62850, match_ai, man);
  const float forward = At<float>(team + kForward);
  const auto body_of = [&](uint32_t who) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), who); };
  const uint64_t body = body_of(man), place = body + kBodyPlace;
  const auto lane = [&](float length, float width) {
    return CallFromPesFrame<bool>(s, pes_fn_140A53DA0, match_ai, marker, place, forward, length, width, 0.0f);
  };
  if (!lane(kNarrowLength, kNarrowWidth) && !lane(kWideLength, kWideWidth)) return false;
  const auto turn = [&](float to) { return std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, forward, to)); };

  const uint64_t target = CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, body);
  const Vec3 at = At<Vec3>(place), to = At<Vec3>(target);
  float bearing = 0.0f;
  if (to.z != at.z || to.x != at.x) {
    bearing = CallFromPesFrame<float>(s, pes_fn_140A92D40, to.x - at.x, to.z - at.z);
    if (0.0f > bearing) bearing += 6.28318548f;
    bearing *= 57.2957764f;
  }
  if (turn(bearing) > kManGoingForward) return false;

  const auto speed_of = [&](uint64_t who) {
    const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
    const uint64_t v = CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, who, s.gpr[RSP] + kVelocityAt, kAhead / fps);
    return At<Vec3>(v);
  };
  const Vec3 mine = speed_of(body);
  const uint64_t his = body_of(marker);
  const Vec3 theirs = speed_of(his);
  const float my_speed = CallFromPesFrame<float>(s, pes_fn_1415A1780, mine.y * mine.y + mine.x * mine.x + mine.z * mine.z);
  const float his_speed = CallFromPesFrame<float>(s, pes_fn_1415A1780, theirs.y * theirs.y + theirs.x * theirs.x + theirs.z * theirs.z);
  const float apart = std::fabs(my_speed - his_speed);
  const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  if (apart > kSpeedsApart / (fps * kPerHour)) return false;
  if (kSideBySide_m > std::fabs(At<float>(place) - At<float>(his + kBodyPlace))) return false;
  const uint64_t his_target = CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, his);
  if (turn(CallFromPesFrame<float>(s, pes_fn_140439EF0, his + kBodyPlace, his_target)) > kMarkerGoingForward) return false;
  if (!(apart > kSpeedsAlike)) return true;
  const float facing = At<float>(his + kBodyFacing);
  const float look = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  const float going = CallFromPesFrame<float>(s, pes_fn_140458740, his, kAhead / look);
  if (!(turn(facing) > kMarkerFacingAway)) return true;
  return !(turn(going) > kMarkerGoingForward);
}

void MarkerGoesAlong(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0xF8;
  const bool yes = GoesAlong(s, match_ai, man);
  s.gpr[RSP] += 0xF8;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A9050, MarkerGoesAlong, 1)
