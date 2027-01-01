// 0x140A90FD0 (rcx where to, rdx from, r8 to, r9 the point): the foot of the point on the segment. Without one the height is -1, which a caller
// tests; a height below nothing of a foot is taken as nothing. UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_replace.hpp"
#include "foot.hpp"

namespace {

using pes::At;
using pes::segment_foot::Vec3;
enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

void Foot(PesState& s) {
  const uint64_t to = s.gpr[RCX], from = s.gpr[RDX], end = s.gpr[R8], point = s.gpr[R9];
  s.gpr[RAX] = to;
  const Vec3 a = At<Vec3>(from), b = At<Vec3>(end);
  Vec3& foot = At<Vec3>(to);
  foot = Vec3{};  // cleared before the point is read
  float share = 0.0f;
  if (!pes::segment_foot::ShareAlong(a, b, At<Vec3>(point), share)) {
    foot.y = pes::segment_foot::kNoFoot;
    return;
  }
  const Vec3& start = At<Vec3>(from);
  const Vec3& finish = At<Vec3>(end);
  const float x = (finish.x - start.x) * share + start.x;
  const float y = (finish.y - start.y) * share + start.y;
  const float z = (finish.z - start.z) * share + start.z;
  foot = Vec3{x, y, z};
  if (0.0f > foot.y) foot.y = 0.0f;
}

}  // namespace

PES_REPLACE_ANSWERS(140A90FD0, Foot, 8, {s.gpr[RCX], sizeof(Vec3)})
