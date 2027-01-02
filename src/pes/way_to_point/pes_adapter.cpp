// Between PES's match and open.hpp.
#include <cmath>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "open.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A92D40) X(14043A0A0) X(140456EA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::Main;
using pes::carrier::Vec3;
using pes::way_to_point::Numbers;

constexpr uint64_t kBodyPlace = 0x55C, kTeamWay = 0x250, kMatchSettings = 0x270, kOnPitch = 0x1748;
constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisViews = 0x228D4, kViewBytes = 88, kViewBearings = 0x16A8;
constexpr uint64_t kEntryBelow = 0x68;  // three registers and 0x50 bytes

struct Seen {
  PesState& s;
  const Numbers& n;
  uint64_t teams;
  int32_t man;
  uint32_t team;
  uint64_t body = 0, record = 0;

  const Vec3& Man() {
    body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
    record = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), team);
    return At<Vec3>(body + kBodyPlace);
  }
  float Heading() { return At<float>(record + kTeamWay); }
  float Bearing(const Vec3& from, const Vec3& to) {
    constexpr float kFullTurnRadians = 6.2831855f, kDegrees = 57.295776f;
    float radians = CallFromPesFrame<float>(s, pes_fn_140A92D40, to.x - from.x, to.z - from.z);
    if (0.0f > radians) radians += kFullTurnRadians;
    return radians * kDegrees;
  }
  float Angle(float a, float b) { return CallFromPesFrame<float>(s, pes_fn_14043A0A0, a, b); }
  uint32_t NearestOpponent(const Vec3& point) {
    const uint64_t on_pitch = At<uint64_t>(Main() + kMatchSettings) + kOnPitch;
    uint32_t own = team;
    const int32_t others = CallFromPesFrame<int32_t>(s, pes_fn_140456EA0, pes::carrier::AddressOf(own));
    float nearest = n.none_squared;
    uint32_t found = 255;
    for (int k = 0; k < 11; ++k) {
      const uint32_t opponent = uint32_t(others * 11 + k);
      if (opponent > 21 || At<uint8_t>(on_pitch + int64_t(others * 11) + k) == 0) continue;
      const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), opponent);
      const Vec3& at = At<Vec3>(his + kBodyPlace);
      const float dx = at.x - point.x, dz = at.z - point.z;
      const float away = dz * dz + dx * dx;
      if (nearest > away) {
        nearest = away;
        found = opponent;
      }
    }
    return found;
  }
  float BearingTo(uint32_t opponent) {
    uint64_t view = At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisViews;
    if (man < 22) view += int64_t(man) * int64_t(kViewBytes);
    return At<float>(view + 4 * uint64_t(opponent) + kViewBearings);
  }
  void Look(uint32_t opponent) { CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), opponent); }
};

// (teams, man, point, byte) -> whether
void WayLeadsClear(PesState& s) {
  using namespace pes::way_to_point;
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
  const uint64_t teams = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  const Vec3& point = At<const Vec3>(s.gpr[R8]);
  if (uint8_t(s.gpr[R9]) >= kPes.level_below) {
    s.gpr[RAX] &= ~uint64_t{0xFF};
    return;
  }
  Seen seen{s, kPes, teams, man, man >= 11 && man < 22 ? 1u : 0u};
  s.gpr[RSP] -= kEntryBelow;
  const bool clear = LeadsClear(kPes, seen, point);
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = clear;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A7960, WayLeadsClear, 1)
