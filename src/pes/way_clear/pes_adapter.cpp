// Between PES's match and clear.hpp: is the way from the noted target to a place clear (0x140676530).
#include <bit>
#include <cstdint>
#include <cmath>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "clear.hpp"

#define PES_FUNCTIONS(X) X(1405969B0) X(1405997F0) X(140439E50) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xF8;  // PES's stack below its caller's: what it calls runs there
// Where on it (and in its caller's room above) PES keeps what it lends out.
constexpr uint64_t kAhead = 0x20, kBearing = 0x108;
constexpr uint64_t kRecordTeams = 0x18, kAnalysisTarget = 0x2482C, kMotionAt = 0x55C, kMotionVelocity = 0x574, kMatchFlags = 0x1748;

// (the record, the man, the place) -> whether
void Clear(PesState& s) {
  namespace way = pes::way_clear;
  const way::Numbers& n = way::kPes;
  const uint64_t entry = s.gpr[RSP], record = s.gpr[RCX], place = s.gpr[R8], stack = entry - kFrame;
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] = stack;
  const uint64_t target = At<uint64_t>(record + kRecordTeams) + kAnalysisTarget, match = At<uint64_t>(Main() + kMainMatch);
  const int side = man >= kTeamSize && man < kPlayers, theirs = side ^ 1;
  const uint32_t holder = CallFromPesFrame<uint32_t>(s, pes_fn_1405969B0, record, side);
  bool clear = false;
  if (holder <= uint32_t(kPlayers - 1)) {
    const int ticks = CallFromPesFrame<int>(s, pes_fn_1405997F0, record, uint32_t(man), holder);
    const float the_way = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, stack + kBearing, target, place));
    const auto to = [&](uint64_t him) { return At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, stack + kBearing, target, him)); };
    const auto squared = [&](const Vec3& him) {
      const Vec3& t = At<Vec3>(target);
      return (him.z - t.z) * (him.z - t.z) + (him.x - t.x) * (him.x - t.x);
    };
    // PES passes over the men its flag is up for (0x1748), here and below.
    const auto is_looked_at = [&](int him) { return uint32_t(him) > uint32_t(kPlayers - 1) || !At<uint8_t>(match + kMatchFlags + him); };
    clear = true;
    for (int i = 0; clear && i < kTeamSize; ++i) {
      const int him = theirs * kTeamSize + i;
      if (!is_looked_at(him)) continue;
      const uint64_t at = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(him)) + kMotionAt;
      const float d = squared(At<Vec3>(at));
      if (n.on_the_target_squared > d) clear = false;
      else if (!(d > n.near_squared) && way::IsInTheSector(the_way, to(at), n)) clear = false;
    }
    Vec3& ahead = At<Vec3>(stack + kAhead);
    if (clear) ahead = {0, 0, 0};
    for (int i = 0; clear && i < kTeamSize; ++i) {
      const int him = theirs * kTeamSize + i;
      if (!is_looked_at(him)) continue;
      const uint64_t motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(him));
      const Vec3 &at = At<Vec3>(motion + kMotionAt), &v = At<Vec3>(motion + kMotionVelocity);
      const float t = float(uint32_t(ticks));  // PES converts the count as not signed
      ahead = {t * v.x + at.x, t * v.y + at.y, t * v.z + at.z};
      if (!(squared(ahead) > n.near_squared) && way::IsInTheSector(the_way, to(stack + kAhead), n)) clear = false;
    }
  }
  s.gpr[RSP] = entry;
  s.gpr[RAX] = clear;
}

}  // namespace

PES_REPLACE_ANSWERS(140676530, Clear, 1)
