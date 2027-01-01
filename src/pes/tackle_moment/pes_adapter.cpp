// Between PES's match and moment.hpp: 0x140971450(tackler, man, spot).
#include "../defence_match.hpp"
#include "../keeper_memory.hpp"
#include "../pes_replace.hpp"
#include "moment.hpp"

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(140A48A10) X(140A48910) X(140A627E0) X(1406B3D60) X(1409F9600) X(140439E50) X(140481B00) X(14043B8B0) X(140A6E150) X(140A6E6B0) X(140A6E5E0) \
  X(140A6E090) X(141E532D0) X(140A6C6D0) X(1404583B0) X(141E5D4C0) X(140A3E190) X(140A539D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::keeper;
using namespace pes::tackle_moment;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBodyPosition = 0x55C, kBodyFacing = 0x554, kAnalysisAngles = 0x228D4 + 0x16A8, kHeUnknown30 = 0x30;
constexpr uint64_t kEventsAt = 0xE0, kEventWhen = 0x10, kMotionFrame = 0x1A, kMotionContact = 0x1C, kReactionSeconds = 0x1B8;

bool IsTheMoment(PesState& s, uint64_t self, uint64_t man_at, uint64_t spot_at) {
  const Numbers& n = kPes;
  const Thinks& he = At<Thinks>(self);
  const uint64_t base = s.gpr[RSP];  // PES's stack at its calls
  const uint64_t analysis = At<uint64_t>(he.teams + kTeamsAnalysis);
  const uint64_t me = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), he.player);
  const uint64_t him = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(man_at));
  const uint64_t motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), At<uint32_t>(man_at));
  const uint64_t facing = me + kBodyFacing;
  const float apart = FacingApart(OffBy(At<float>(him + kBodyFacing), At<float>(facing)));

  const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, he.teams, 0);
  if (carrier <= 21) {
    uint16_t way = CallFromPesFrame<uint16_t>(s, pes_fn_1406B3D60, he.motions, 7, -1);
    if (way == 0) way = 0x11;
    if (!CallFromPesFrame<bool>(s, pes_fn_1409F9600, self, man_at, way)) return false;
  }
  const float to_spot = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, base + 0xF0, me + kBodyPosition, spot_at));
  if (n.facing_the_spot > OffBy(to_spot, At<float>(facing)) && OffBy(At<float>(him + kBodyFacing), At<float>(facing)) > n.behind_him) {
    const int64_t mine = int32_t(he.player);
    const uint64_t rows = analysis + kAnalysisAngles + (int32_t(he.player) < 22 ? mine * 0x58 : 0);
    const int64_t other = At<int32_t>(man_at);
    const float between = At<float>(rows + other * 4);
    if (n.near_angle > CallFromPesFrame<float>(s, pes_fn_140481B00, facing, between) &&
        n.near > CallFromPesFrame<float>(s, pes_fn_14043B8B0, analysis, he.player, uint32_t(other)))
      return false;
  }

  const int kind = At<int8_t>(motion + 1);
  if (CallFromPesFrame<bool>(s, pes_fn_140A6E150, kind)) {
    const uint16_t contact = At<uint16_t>(motion + kMotionContact);
    if (contact != 0 && uint32_t(At<uint16_t>(motion + kMotionFrame)) < uint32_t(contact) + n.motion_ends_in &&
        CallFromPesFrame<uint8_t>(s, pes_fn_140A6E6B0, him) != 0)
      return false;
  } else {
    if (CallFromPesFrame<bool>(s, pes_fn_140A6E5E0, int(At<int8_t>(motion + 1)))) return false;
    if (CallFromPesFrame<bool>(s, pes_fn_140A6E090, int(At<int8_t>(motion + 1)))) return true;
    if (carrier > 21) return true;
  }

  const auto may_anyway = [&] { return CallFromPesFrame<bool>(s, pes_fn_140A539D0, he.teams, he.player, 1.0f, 1); };
  constexpr float kKmhPerMetreASecond = 0.6944444f;
  const float slowest = kKmhPerMetreASecond / CallFromPesFrame<float>(s, pes_fn_141E532D0);
  const Vec3& step = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, him, base + 0x20, slowest));
  const float x = step.x, y = step.y, z = step.z;
  const float speed = KmPerHour(CallFromPesFrame<float>(s, pes_fn_141E532D0), x, y, z);
  const Vec3& spot = At<Vec3>(spot_at);
  const Vec3& his = At<Vec3>(him + kBodyPosition);
  const Vec3& my = At<Vec3>(me + kBodyPosition);
  if (n.he_stands > speed && CallFromPesFrame<uint8_t>(s, pes_fn_140A6E6B0, him) == 0) {
    if (Squared(his.x - spot.x, his.z - spot.z) > n.standing_far_squared) return true;
    return may_anyway();
  }
  const float margin = apart + n.margin;
  const uint64_t bearing = CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, base + 0xF0, me + kBodyPosition, spot_at);
  if (!(n.faces_within > CallFromPesFrame<float>(s, pes_fn_1404583B0, facing, bearing))) return may_anyway();
  if (!(Squared(his.x - spot.x, his.z - spot.z) - Squared(my.x - spot.x, my.z - spot.z) > margin * margin)) return may_anyway();

  const uint64_t table = CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, At<uint64_t>(self + kHeUnknown30), n.reaction);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint64_t events = At<uint64_t>(he.teams + kEventsAt);
  float seconds = 0;
  if (carrier <= 21 && he.player != carrier) seconds = At<float>(table + kReactionSeconds);
  const int wait = int(CallFromPesFrame<float>(s, pes_fn_141E532D0) * seconds);
  const int now = At<int32_t>(match + kMatchFrame);
  const uint64_t last = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0);
  if (now - At<int32_t>(last + kEventWhen) > wait) return true;
  return may_anyway();
}

void MayTackleNow(PesState& s) {
  const uint64_t self = s.gpr[RCX], man = s.gpr[RDX], spot = s.gpr[R8];
  s.gpr[RSP] -= 0xE8;
  const bool answer = IsTheMoment(s, self, man, spot);
  s.gpr[RSP] += 0xE8;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(140971450, MayTackleNow, 1, {s.gpr[R8], 12})
