// Between PES's match and where a run's circle meets an edge of the pitch: 0x1405B8DC0. All its numbers are the pitch's.
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A90930)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0xE8;  // PES's own stack below the return address: five pushes and 0xC0
constexpr uint64_t kPlace = 0x55C, kPitch = 0x2AA8, kHalfLength = 0x00, kHalfWidth = 0x04, kTeamWay = 0x254, kTeamKeepsLine = 0x255;
constexpr uint64_t kAnalysisTheirLine = 0x44, kLineBytes = 0x14, kAskedPlayer = 0x4, kShape = 0x28;

void KeepInside(PesState& s, Vec3& place, uint64_t run, uint64_t asked, uint64_t ctx) {
  const int32_t me = At<int32_t>(asked + kAskedPlayer);
  const int side = me >= 11 && me < 22;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const auto pitch = [](uint64_t what) { return At<float>(At<uint64_t>(Main() + kPitch) + what); };
  const float way = float(At<int8_t>(team + kTeamWay));
  const float limit = At<uint8_t>(team + kTeamKeepsLine) != 0 ? At<float>(At<uint64_t>(ctx + 0x18) + uint64_t(side ^ 1) * kLineBytes + kAnalysisTheirLine)
                                                              : way * pitch(kHalfLength);

  bool beyond = false, wide = false;
  float along = 0, across = 0;
  if (0 > (limit - place.x) * way) {
    beyond = true;
    along = limit;
  } else {
    const float back = -(way * pitch(kHalfLength));
    if (0 > (place.x - back) * way) {
      beyond = true;
      along = back;
    }
  }
  const float z = place.z, half_width = pitch(kHalfWidth);
  if (std::abs(z) > half_width) {
    wide = true;
    across = half_width * (0 <= z ? 1.0f : -1.0f);
  }
  if (!beyond && !wide) return;
  if (beyond && wide) {  // the edge he is further beyond
    if (std::abs(across - z) <= std::abs(along - place.x)) beyond = false;
    else wide = false;
  }

  Vec3 from{}, to{};
  if (beyond) {
    from.x = to.x = along;
    from.z = -pitch(kHalfWidth);
    to.z = pitch(kHalfWidth);
  } else {
    from.x = -(way * pitch(kHalfLength));
    to.x = way * pitch(kHalfLength);
    from.z = to.z = across;
  }
  float first = 0, second = 0;
  if (CallFromPesFrame<int32_t>(s, pes_fn_140A90930, AddressOf(first), AddressOf(second), AddressOf(from), AddressOf(to), run + kShape) < 2) return;
  const float dx = to.x - from.x, dy = to.y - from.y, dz = to.z - from.z;
  const Vec3 meets[2] = {{dx * first + from.x, dy * first + from.y, dz * first + from.z}, {dx * second + from.x, dy * second + from.y, dz * second + from.z}};

  const uint64_t my = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(asked + kAskedPlayer));
  const uint64_t field = At<uint64_t>(Main() + kPitch);
  const auto on_pitch = [field](const Vec3& at) {
    return !(std::abs(at.x) > At<float>(field + kHalfLength)) && !(std::abs(at.z) > At<float>(field + kHalfWidth));
  };
  int best = on_pitch(meets[0]) ? 0 : -1;
  if (on_pitch(meets[1])) {
    if (best == -1) {
      best = 1;
    } else {
      const Vec3& at = At<Vec3>(my + kPlace);
      const float z0 = at.z - meets[0].z, x0 = at.x - meets[0].x, z1 = at.z - meets[1].z, x1 = at.x - meets[1].x;
      if (!(z0 * z0 + x0 * x0 <= z1 * z1 + x1 * x1)) best = 1;
    }
  }
  if (best == -1) return;
  place = meets[best];
}

void RunKeepInside(PesState& s) {
  Vec3& place = At<Vec3>(s.gpr[1]);
  const uint64_t run = s.gpr[2], asked = s.gpr[8], ctx = s.gpr[9], stack = s.gpr[4];
  s.gpr[4] = stack - kFrame;
  KeepInside(s, place, run, asked, ctx);
  s.gpr[4] = stack;
}

}  // namespace

PES_REPLACE(1405B8DC0, RunKeepInside, {s.gpr[1], 12}, {s.gpr[4] + 8, 0x20, true})
