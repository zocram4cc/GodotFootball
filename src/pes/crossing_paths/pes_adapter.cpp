// 0x1405A1CC0. The rules are short and every fact is a question to PES, asked leg by leg, so the walk stays here.
#include <cmath>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                \
  X(140A627E0) X(140A489F0) X(140A58320) X(140A48A10) X(140A76240) X(140439EF0) X(140A8F7C0) X(141E532D0) X(140A6C6D0) X(1404C8DC0)     \
  X(14043C430) X(140A6E6B0) X(140A74160) X(140A76210) X(140A90D80) X(140655660)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;
using pes::carrier::Main;
using pes::carrier::Vec3;

constexpr uint64_t kTeamsAnalysis = 0x18, kViewBytes = 200, kViewPlaceOf = 0x22EFE, kViewFigures = 0x22E50, kBodyPlace = 0x55C;
constexpr uint64_t kEntryBelow = 0xE8;  // three registers and 0xD0 bytes

float Square(float x, float z) { return z * z + x * x; }

bool Crosses(PesState& s, uint64_t teams, int32_t man) {
  const pes::crossing_paths::Numbers& n = pes::crossing_paths::kPes;
  const int32_t other = CallFromPesFrame<int32_t>(s, pes_fn_140A627E0, teams, 0);
  if (uint32_t(other) > 21) return false;
  const uint64_t view = At<uint64_t>(teams + kTeamsAnalysis) + uint64_t(other) * kViewBytes;
  if (uint32_t(man) <= 21) {
    const uint32_t base = man < 11 ? 0 : 11;
    const uint32_t entry = uint32_t(At<uint8_t>(view + int64_t(man) + kViewPlaceOf)) + base;
    if (At<float>(view + kViewFigures + 8 * uint64_t(entry)) > n.near_mate) return false;
  }
  const auto doing = [&] {
    const uint64_t plan = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), other);
    return CallFromPesFrame<int32_t>(s, pes_fn_140A58320, plan);
  };
  if (doing() == 5) return false;
  if (doing() == 0) return false;

  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), other);
  const uint64_t place = body + kBodyPlace;
  const uint64_t target = CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, body);
  float way = CallFromPesFrame<float>(s, pes_fn_140439EF0, place, target);
  Vec3 ahead = At<Vec3>(place);
  if (0.0f > way)
    way += 360.0f;
  else if (!(way < 360.0f))
    way -= 360.0f;
  CallFromPesFrame<uint64_t>(s, pes_fn_140A8F7C0, AddressOf(ahead), AddressOf(way), n.look_ahead_m);

  float speed_room[4] = {};
  const float rate = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  const Vec3& velocity =
      At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, body, AddressOf(speed_room), 0.6944444179534912f / rate));
  const float speed = std::sqrt(velocity.y * velocity.y + velocity.x * velocity.x + velocity.z * velocity.z);
  if (CallFromPesFrame<float>(s, pes_fn_1404C8DC0, n.moving) > speed) return false;

  const float slow = CallFromPesFrame<float>(s, pes_fn_14043C430, n.slow);
  const float fast = CallFromPesFrame<float>(s, pes_fn_14043C430, n.fast) * n.fast_share;
  float share = 0.0f;
  if (!(slow >= speed)) share = speed < fast ? (speed - slow) / (fast - slow) : 1.0f;
  float width = share * n.width_by_speed_m;

  const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  width += n.width_m;
  width *= width;
  const uint8_t legs = uint8_t(CallFromPesFrame<uint64_t>(s, pes_fn_140A6E6B0, his));
  const uint8_t next = uint8_t(CallFromPesFrame<uint64_t>(s, pes_fn_140A74160, his));
  {
    const uint64_t plan = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man);
    CallFromPesFrame<int32_t>(s, pes_fn_140A58320, plan);  // asked, not used
    CallFromPesFrame<float>(s, pes_fn_14043C430, 22.5f);
  }
  if (legs <= 1) return false;
  for (uint8_t i = 1; i < legs; ++i) {
    if (next > i) continue;
    const uint64_t end_at = CallFromPesFrame<uint64_t>(s, pes_fn_140A76210, his, uint32_t(i));
    const uint64_t start_at = CallFromPesFrame<uint64_t>(s, pes_fn_140A76210, his, uint32_t(i - 1));
    Vec3 crossing{0.0f, 0.0f, 0.0f};
    if (!CallFromPesFrame<bool>(s, pes_fn_140A90D80, AddressOf(crossing), start_at, end_at, place, AddressOf(ahead))) continue;
    const Vec3& start = At<Vec3>(start_at);
    const Vec3& end = At<Vec3>(end_at);
    const Vec3& here = At<Vec3>(his + kBodyPlace);
    // On this leg, and already past the crossing: no.
    if (Square(start.x - end.x, start.z - end.z) > Square(here.x - end.x, here.z - end.z) &&
        Square(here.x - start.x, here.z - start.z) > Square(crossing.x - start.x, crossing.z - start.z))
      continue;
    const Vec3& mates = At<Vec3>(place);
    if (Square(mates.x - crossing.x, mates.z - crossing.z) > width) continue;
    const int32_t mine = CallFromPesFrame<int32_t>(s, pes_fn_140655660, teams, man, AddressOf(crossing), 0, uint8_t(0));
    const int32_t others = CallFromPesFrame<int32_t>(s, pes_fn_140655660, teams, other, AddressOf(crossing), 0, uint8_t(0));
    float later = CallFromPesFrame<float>(s, pes_fn_141E532D0) * n.later_seconds;
    later += 0.5f;
    if (mine >= int32_t(uint32_t(uint64_t(later)) + uint32_t(others))) return true;
  }
  return false;
}

// (teams, man) -> whether
void AskCrossing(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
  const uint64_t teams = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kEntryBelow;
  const bool crosses = Crosses(s, teams, man);
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = crosses;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A1CC0, AskCrossing, 1)
