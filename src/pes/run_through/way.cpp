// UNPROVEN: not built, not compared.
#include "way.hpp"

#include <cmath>

#include "../carrier_memory.hpp"
#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(141E532D0) X(140A6C6D0) X(140458740) X(14043A0A0) X(140A74F00) X(140A75030) X(140439EF0) X(140A8F7C0)       \
  X(140A750A0) X(140594A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::run_through {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kAskerAnalysis = 0x18;
constexpr uint64_t kNearestOfMan = 0x22E4C, kNearestBytesOfMan = 200, kSideBytes = 0x58, kRankOfMan = 0xB2;  // the analysis' lists
constexpr uint64_t kTeamHeadingDeg = 0x250, kMotionVelocity = 0x574;
constexpr int kKind = 3;  // what 0x140594A10 is asked for (OPEN)

const Numbers& n = kPes;

}  // namespace

bool Open(PesState& s, uint64_t asker, int32_t man, uint64_t point) {
  const uint64_t analysis = At<uint64_t>(asker + kAskerAnalysis);
  const int side = man >= 11 && man < 22;
  const int opponents = side ^ 1;
  const uint64_t list = analysis + kNearestOfMan + (man < 22 ? kNearestBytesOfMan * int64_t(man) : 0);
  const uint32_t nearest = At<uint32_t>(list + (opponents < 2 ? kSideBytes * uint64_t(opponents) : 0));
  if (!IsPlayer(nearest)) return false;
  const uint64_t entry = list + 8 * (At<uint8_t>(list + kRankOfMan + nearest) + uint64_t(nearest < 11 ? 0 : 11));
  if (At<float>(entry + 4) > n.marked_within_squared) return false;

  const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(man));
  const auto fps = [&] { return pes::CallFromPesFrame<float>(s, pes_fn_141E532D0); };
  float run[4] = {};
  const Vec3& velocity = At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, body, AddressOf(run), n.slow_run / fps()));
  const float vx = velocity.x, vz = velocity.z;
  const float moving = n.moving / (fps() * n.per_second);
  if (moving * moving > vz * vz + vx * vx) return false;  // as good as standing
  {
    const float way = pes::CallFromPesFrame<float>(s, pes_fn_140458740, body, n.slow_run / fps());
    const float heading = At<float>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamHeadingDeg);
    if (std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, heading, way)) > n.off_their_way) return false;
  }

  const float frames = float(uint32_t(int64_t(fps() * n.ahead + 0.5f)));
  const uint64_t now = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(man));
  const Vec3 &at = At<Vec3>(now + kMotionPosition), &runs = At<Vec3>(now + kMotionVelocity);
  float start[4] = {frames * runs.x + at.x, frames * runs.y + at.y, frames * runs.z + at.z, 0};
  alignas(16) uint8_t path[0x560] = {};  // PES's own record of a way
  const auto add = [&](uint64_t p) { pes::CallFromPesFrame(s, pes_fn_140A75030, AddressOf(path), p, -1.0f, 0); };
  pes::CallFromPesFrame(s, pes_fn_140A74F00, AddressOf(path));
  add(AddressOf(start));
  add(point);
  float angle[4] = {pes::CallFromPesFrame<float>(s, pes_fn_140439EF0, AddressOf(start), point)};
  if (0.0f > angle[0])
    angle[0] += 360.0f;
  else if (angle[0] >= 360.0f)
    angle[0] -= 360.0f;
  const Vec3& through = At<Vec3>(point);
  float past[4] = {through.x, through.y, through.z, 0};
  pes::CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(past), AddressOf(angle), n.beyond);
  add(AddressOf(past));
  pes::CallFromPesFrame(s, pes_fn_140A750A0, AddressOf(path));
  return pes::CallFromPesFrame<bool>(s, pes_fn_140594A10, asker, uint32_t(man), AddressOf(path), kKind, -1.0f);
}

}  // namespace pes::run_through
