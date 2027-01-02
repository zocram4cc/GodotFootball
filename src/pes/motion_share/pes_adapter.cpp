// Between PES's match and share.hpp: 0x1409F34A0(he, asked, body), a float.
#include <bit>

#include "../defence_match.hpp"
#include "../keeper_memory.hpp"
#include "../pes_replace.hpp"
#include "../translated/pes_dispatch.hpp"
#include "share.hpp"

#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A48A10) X(140A48910) X(140A48A30) X(140439E50) X(140A3E190) X(140A6E340) X(140479470) X(141EB50B0) X(14046F230) X(140A627E0) X(140A6E0D0) \
  X(140A6E450) X(140A6CE10) X(1409F4CA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::keeper;
using namespace pes::motion_share;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kAnalysisWayOfMan = 0x247D4, kAnalysisUnknown2600C = 0x2600C, kEventsAt = 0xE0, kBodyPosition = 0x55C, kBodyFacing = 0x554;
constexpr uint64_t kAskedPoint = 0x20, kAskedKind = 0x5C, kAskedValue = 0x5E4, kTeamMan = 0x78, kTeamCounts = 0x6A4, kTeamJobs = 0xA2A0;
constexpr uint64_t kPlayPhase = 0x116C, kMotionsObject = 0xAC0, kVirtualAsks = 0x20;

float Share(PesState& s, uint64_t self, uint64_t asked, uint64_t at_body) {
  const Numbers& n = kPes;
  const Thinks& he = At<Thinks>(self);
  const uint64_t base = s.gpr[RSP];  // PES's stack at its calls
  const uint64_t bearing_at = base + 0xD0, step_at = base + 0x20, way_at = base + 0xD8;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint64_t me = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), he.player);
  At<uint64_t>(bearing_at) = me;
  const uint64_t motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), he.player);
  const uint64_t events = At<uint64_t>(he.teams + kEventsAt);
  const uint64_t analysis = At<uint64_t>(he.teams + kTeamsAnalysis);
  const int side = (int(he.player) >= 11 && int(he.player) < 22) ? 1 : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t pads = At<uint64_t>(Main() + kMainPads);
  const float turned_round = WrappedTwice(At<float>(analysis + uint64_t(int64_t(int32_t(he.player)) * 4) + kAnalysisWayOfMan) + 180);
  const float off = OffBy(turned_round, At<float>(at_body + kBodyFacing));
  CallFromPesFrame(s, pes_fn_140439E50, bearing_at, me + kBodyPosition, asked + kAskedPoint);

  const uint64_t last = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0);
  if (At<int32_t>(last) == 0xE && At<uint32_t>(analysis + kAnalysisUnknown2600C) == he.player) return 1;
  if (At<int32_t>(match + kPlayPhase) == 2) return 0;

  if (CallFromPesFrame<bool>(s, pes_fn_140A6E340, int(At<int8_t>(motion + 1))) && CallFromPesFrame<bool>(s, pes_fn_140479470, pads, he.player)) {
    const int32_t kind = At<int32_t>(asked + kAskedKind);
    if (kind == 0) return 0;
    if (kind == 4) return 1;
    const uint64_t step = CallFromPesFrame<uint64_t>(s, pes_fn_141EB50B0, he.motions, step_at, 1);
    const float heading = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_14046F230, step, way_at));
    if (!(n.ahead > OffBy(heading, At<float>(bearing_at)))) return 1;
    const uint64_t object = he.motions + kMotionsObject;
    const auto asks = pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + kVirtualAsks)).fn;
    return CallFromPesFrame<float>(s, asks, object, 1) >= n.answers_below ? 0.0f : 1.0f;  // a NaN answers 1
  }

  uint32_t id = he.player;
  if (id == CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, he.teams, 0)) return 1;
  const auto number = [&] { return id <= 21 ? id % 11 : 0u; };
  if (At<uint32_t>(team + kTeamMan) == id && At<int32_t>(team + kTeamCounts + number() * 4) == 0) return 1;
  const uint8_t kind = At<uint8_t>(motion + 1);
  if (kind == 0x11) return 1;
  if (number() < 11 && At<int32_t>(team + kTeamJobs + number() * 4) == n.held_job) return 1;
  if (At<int32_t>(team + kTeamJobs + number() * 4) == n.told_job) return OfTheJob(off, n);
  if (At<uint32_t>(team + kTeamCounts + number() * 4) > 0) return n.counted;
  if (CallFromPesFrame<bool>(s, pes_fn_140A6E0D0, int(int8_t(kind))) && !CallFromPesFrame<bool>(s, pes_fn_140A6E450, int(At<int8_t>(motion + 1)))) {
    const uint32_t who = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, he.teams, 0);
    const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0);
    if (!CallFromPesFrame<bool>(s, pes_fn_140A6CE10, event, who <= 21 ? 1 : 0, 0)) return n.counted;
  }
  if (!(At<float>(asked + kAskedValue) > 0)) return 0;
  if (At<uint8_t>(motion + 1) == 0x15 && At<uint8_t>(motion + 0x39) == 5) return 1;
  if (CallFromPesFrame<bool>(s, pes_fn_1409F4CA0, self, asked)) return 1;
  return n.otherwise;
}

void SharesIt(PesState& s) {
  const uint64_t self = s.gpr[RCX], asked = s.gpr[RDX], body = s.gpr[R8];
  s.gpr[RSP] -= 0xC8;
  const float share = Share(s, self, asked, body);
  s.gpr[RSP] += 0xC8;
  s.xmm[0][0] = std::bit_cast<uint32_t>(share);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(1409F34A0, SharesIt, {s.gpr[RDX], 0x60})
