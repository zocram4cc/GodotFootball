// Between PES's match and point.hpp: 0x14062EF30(out, asked, man) -> out.
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "point.hpp"

#define PES_FUNCTIONS(X) X(141E532D0) X(140A627E0) X(140A48A10) X(140A62780) X(140A6C6D0) X(140A75740) X(140A48A30) X(140A4C720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::cover_point;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kAskContext = 0x00, kAskSide = 0x10, kContextAnalysis = 0x18, kAnalysisBallHere = 0x2482C;
constexpr uint64_t kBodyPosition = 0x55C, kBodySpeed = 0x574, kTeamDirection = 0x254, kManOnHisWay = 0x36;  // the last OPEN

void Find(PesState& s, uint64_t out, uint64_t asked, uint64_t man) {
  const uint64_t base = s.gpr[RSP];  // PES's stack at its calls
  const uint64_t goal = base + 0x30, scratch = base + 0x40, reach = base + 0x50;
  const int player = At<int32_t>(asked + kAskSide) * 11 + At<int32_t>(man);
  At<uint64_t>(out) = 0;
  At<uint32_t>(out + 8) = 0;
  At<Vec3>(scratch) = At<Vec3>(At<uint64_t>(At<uint64_t>(asked + kAskContext) + kContextAnalysis) + kAnalysisBallHere);
  const uint8_t frames = uint8_t(int64_t(CallFromPesFrame<float>(s, pes_fn_141E532D0) * kPes.carrier_seconds + 0.5f));
  const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, At<uint64_t>(asked + kAskContext), 0);
  Vec3 theirs;
  if (carrier <= 21) {
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), carrier);
    const float ahead = float(frames);
    const Vec3& speed = At<Vec3>(body + kBodySpeed);
    const Vec3& at = At<Vec3>(body + kBodyPosition);
    theirs = Vec3{ahead * speed.x + at.x, ahead * speed.y + at.y, ahead * speed.z + at.z};
  } else {
    theirs = At<Vec3>(scratch);
  }
  CallFromPesFrame(s, pes_fn_140A62780, goal, At<uint64_t>(asked + kAskContext), At<uint32_t>(asked + kAskSide));
  const Vec3& point = At<Vec3>(goal);
  const float dz = theirs.z - point.z, dx = theirs.x - point.x;
  const float pull = Pull(std::sqrt(dz * dz + dx * dx));

  const uint64_t me = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  constexpr float kKmhPerMetreASecond = 0.6944444f;
  const float slowest = kKmhPerMetreASecond / CallFromPesFrame<float>(s, pes_fn_141E532D0);
  const Vec3& step = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, again, scratch, slowest));
  const float speed = std::sqrt(step.y * step.y + step.x * step.x + step.z * step.z);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  CallFromPesFrame(s, pes_fn_140A75740, body, reach, uint32_t(frames), me + kBodyPosition, speed, 1);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(asked + kAskSide));
  const uint8_t direction = At<uint8_t>(team + kTeamDirection);
  float reach_up = At<float>(reach);
  if (CallFromPesFrame<bool>(s, pes_fn_140A4C720, At<float>(me + kBodyPosition), reach_up, direction, 0.0f))
    At<float>(reach) = reach_up = At<float>(me + kBodyPosition);

  Vec3& to = At<Vec3>(out);
  if (At<uint8_t>(man + kManOnHisWay) != 0) {
    to = At<Vec3>(reach);
    if (CallFromPesFrame<bool>(s, pes_fn_140A4C720, theirs.x, to.x, direction, 0.0f)) to.x = theirs.x;
  } else {
    to = theirs;
    if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, to.x, reach_up, direction, 0.0f)) to.x = At<float>(reach);
  }
  const float x = Towards(to.x, theirs.x, pull), z = Towards(to.z, theirs.z, pull);
  to.x = x;
  to.z = z;
}

void HeadsThere(PesState& s) {
  const uint64_t out = s.gpr[RCX], asked = s.gpr[RDX], man = s.gpr[R8];
  s.gpr[RSP] -= 0xC8;
  Find(s, out, asked, man);
  s.gpr[RSP] += 0xC8;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14062EF30, HeadsThere, 8, {s.gpr[RCX], 12})
