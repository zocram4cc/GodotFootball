// PES's 0x140605180: (the run's context, a man) -> is the man with the ball carrying it across towards the man's side, so that a run makes sense?
// He has had it a second; the man is not ahead of where he will be in 0.7 s and within 8 m of it across; that place is inside the box's width;
// his way and where he is going are both 5 to 120 degrees off straight ahead, to the man's side; and he goes 10 km/h or more.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../vectors.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A627E0) X(140A3E840) X(141E532D0) X(140A48A10) X(140458740) X(140A76240) X(140A92D40) X(14043A0A0) X(140439FE0) X(140A6C6D0)    \
  X(1415A1780) X(1404C8DC0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using pes::runs::Context;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainPitch = 0x2AA8, kBoxHalfWidth = 0x1C, kEventsOfMatchAi = 0xE0, kAnalysisOfMatchAi = 0x18;
constexpr uint64_t kForward = 0x250, kDirection = 0x254, kFacing = 0x554, kPlace = 0x55C, kStep = 0x574;
constexpr float kHadIt_s = 1.0f, kAhead_s = 0.7f, kAcross_m = 8.0f, kAhead = 0.6944444444444444f;
constexpr float kOffLeast_deg = 5.0f, kOffMost_deg = 120.0f, kFacingOff_deg = 55.0f, kSpeed_kmh = 10.0f;

bool Carries(PesState& s, const Context& c, uint32_t man) {
  const uint32_t holder = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, c.match_ai, 0);
  if (holder > 21) return false;
  const uint32_t had = CallFromPesFrame<uint32_t>(s, pes_fn_140A3E840, At<uint64_t>(c.match_ai + kEventsOfMatchAi), 0);  // rdx is still the 0 of the call before
  const auto fps = [&] { return CallFromPesFrame<float>(s, pes_fn_141E532D0); };
  if (had < uint32_t(int64_t(fps() + 0.5f))) return false;
  const float direction = float(At<int8_t>(c.team + kDirection));
  const auto body_of = [&](uint32_t who) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), who); };
  const uint64_t mine = body_of(man), his = body_of(holder);
  const float frames = float(uint32_t(int64_t(fps() * kAhead_s + 0.5f)));
  const float z = frames * At<float>(his + kStep + 8) + At<float>(his + kPlace + 8);
  const float x = frames * At<float>(his + kStep) + At<float>(his + kPlace);
  if (direction * At<float>(mine + kPlace) > direction * x) return false;
  if (std::fabs(At<float>(mine + kPlace + 8) - z) > kAcross_m) return false;
  if (std::fabs(z) > At<float>(At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch) + kBoxHalfWidth)) return false;

  const float forward = At<float>(c.team + kForward);
  const float way_fps = fps();
  const float way = CallFromPesFrame<float>(s, pes_fn_140458740, his, kAhead / way_fps);
  const Vec3 to = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, his));
  float going = 0.0f;
  if (to.z != z || to.x != x) {
    going = CallFromPesFrame<float>(s, pes_fn_140A92D40, to.x - x, to.z - z);
    if (0.0f > going) going += 6.28318548f;
    going *= 57.2957764f;
  }
  const auto turn = [&](float from, float towards) { return CallFromPesFrame<float>(s, pes_fn_14043A0A0, from, towards); };
  const float off_way = turn(forward, way);
  if (kOffLeast_deg > std::fabs(off_way)) return false;
  const float off_going = turn(forward, going);
  if (kOffLeast_deg > std::fabs(off_going)) return false;
  if (std::fabs(off_way) > kOffMost_deg || std::fabs(off_going) > kOffMost_deg) return false;
  if (std::fabs(turn(going, At<float>(his + kFacing))) > kFacingOff_deg) return false;
  const uint64_t analysis = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi);
  const float to_man = turn(forward, CallFromPesFrame<float>(s, pes_fn_140439FE0, analysis, holder, man));
  const auto side_of = [](float a) { return 0.0f > a ? -1.0f : 1.0f; };
  if (side_of(to_man) != side_of(off_way) || side_of(to_man) != side_of(off_going)) return false;
  const float look = fps();
  const uint64_t v = CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, his, s.gpr[RSP] + 0x20, kAhead / look);
  const Vec3 velocity = At<Vec3>(v);
  const float speed = CallFromPesFrame<float>(s, pes_fn_1415A1780, velocity.z * velocity.z + velocity.x * velocity.x);
  return !(CallFromPesFrame<float>(s, pes_fn_1404C8DC0, kSpeed_kmh) > speed);
}

void CarriesAcross(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0xD8;
  const bool yes = Carries(s, c, man);
  s.gpr[RSP] += 0xD8;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140605180, CarriesAcross, 1)
