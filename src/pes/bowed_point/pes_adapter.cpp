// Between PES's match and bowed.hpp: 0x14211C380 (room for the point, and on the stack: from, to, control, roundness) answers its room.
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "bowed.hpp"

#define PES_FUNCTIONS(X) \
  X(140474C40) X(140A91120)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::bowed_point;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4, R9 = 9 };
constexpr uint64_t kFrame = 0xC8;  // PES's stack below its caller's; the locals below lie where PES has them
constexpr uint64_t kControlPoint = 0x20, kOnTheLine = 0x30;
constexpr uint64_t kShare = 0x08, kFrom = 0x28, kTo = 0x30, kControl = 0x38, kRoundness = 0x40;  // from the entry

void BowedPointReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], frame = entry - kFrame, out = s.gpr[RCX], fourth = s.gpr[R9];
  const uint64_t from = At<uint64_t>(entry + kFrom), to = At<uint64_t>(entry + kTo), control = At<uint64_t>(entry + kControl);
  s.gpr[RSP] = frame;
  At<float>(entry + kShare) = 0.f;
  const bool projects = CallFromPesFrame<bool>(s, pes_fn_140A91120, entry + kShare, from, to, fourth);
  float t = At<float>(entry + kShare);
  if (projects) {
    t = Kept(t);
    At<float>(entry + kShare) = t;
  }
  const float fx = At<float>(from), fy = At<float>(from + 4), fz = At<float>(from + 8);
  const float tx = At<float>(to), ty = At<float>(to + 4), tz = At<float>(to + 8);
  const float dx = tx - fx, dz = tz - fz;
  const float px = fx + dx * t, py = fy + (ty - fy) * t, pz = fz + dz * t;
  At<float>(frame + kOnTheLine) = px;
  At<float>(frame + kOnTheLine + 4) = py;
  At<float>(frame + kOnTheLine + 8) = pz;
  const float length = dz * dz + dx * dx;
  if (length > (pz - tz) * (pz - tz) + (px - tx) * (px - tx)) {
    const float z = pz - fz, x = px - fx;
    t = std::sqrt(z * z + x * x) / std::sqrt(length);
    t = Mirrored(t);
    At<float>(entry + kShare) = t;
  }
  const float draw = Draw(t, At<float>(entry + kRoundness));
  const float cy = At<float>(control + 4);
  At<float>(frame + kControlPoint) = (At<float>(control) - tx) * draw + tx;
  At<float>(frame + kControlPoint + 4) = (cy - At<float>(to + 4)) * draw + At<float>(to + 4);
  At<float>(frame + kControlPoint + 8) = (At<float>(control + 8) - tz) * draw + tz;
  CallFromPesFrame(s, pes_fn_140474C40, frame + kOnTheLine, out, frame + kControlPoint);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14211C380, BowedPointReplaced, 8, {s.gpr[RCX], 12})
