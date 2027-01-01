// Between PES's match and arc.hpp.
#include <cmath>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "arc.hpp"

#define PES_FUNCTIONS(X) X(140470D60) X(140474C40) X(140A8F860) X(140A902D0) X(140A8F7C0)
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
using namespace pes::goal_arc;

constexpr uint64_t kField = 0x2AA8, kSideWay = 0x10, kSideSign = 0x14, kSidePost = 0x48;  // of [context + 8]
constexpr uint64_t kConstants = 0x18, kNoTurnFrom = 0xB64, kFullRadiusFrom = 0xB68;
constexpr uint64_t kEntryBelow = 0x118;  // seven registers and 0xE0 bytes

// (out, context, point) -> out
void PlaceOnArc(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
  const Numbers& n = kPes;
  const uint64_t out = s.gpr[RCX], context = s.gpr[RDX];
  const Vec3& point = At<const Vec3>(s.gpr[R8]);
  const uint64_t point_at = s.gpr[R8];
  s.gpr[RSP] -= kEntryBelow;

  const uint64_t ours = At<uint64_t>(context + 8);
  const uint64_t field_at = At<uint64_t>(Main() + kField);
  const float half_length = At<float>(field_at);
  const float goal_x = uint8_t(int64_t(At<float>(ours + kSideSign))) == 1 ? half_length : -half_length;
  const Vec3 goal{goal_x, 0.0f, 0.0f};

  float off_front = 0.0f;
  {
    const float half = At<float>(field_at + 0x08);
    Vec3 mouth{At<float>(ours + kSideSign) * At<float>(field_at), 0.0f, half * (0.0f > point.z ? -1.0f : 1.0f)};
    if (std::fabs(point.z) > half) {
      float turned = 0, bearing = 0;
      float front = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140470D60, ours + kSideWay, AddressOf(turned), 180.0f));
      const uint64_t to_point = CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, AddressOf(mouth), AddressOf(bearing), point_at);
      if (0.0f > front)
        front += 360.0f;
      else if (!(front < 360.0f))
        front -= 360.0f;
      off_front = std::fabs(Wrapped(At<float>(to_point) - front));
    }
  }

  const Field field{At<float>(field_at), At<float>(field_at + 0x08), At<float>(field_at + 0x18), At<float>(field_at + 0x1C)};
  float radius = Radius(n, field, At<float>(ours + kSideSign), point.x, point.z, off_front,
                        At<float>(At<uint64_t>(context + kConstants) + kFullRadiusFrom));
  const float reach = CallFromPesFrame<float>(s, pes_fn_140A8F860, point_at, AddressOf(goal)) * n.reach_share;
  radius = radius < reach ? radius : reach;

  Vec3 from = goal;
  At<Vec3>(out) = goal;
  if (radius > 0.0f) {
    Vec3 crossing[2] = {};
    if (CallFromPesFrame<bool>(s, pes_fn_140A902D0, AddressOf(crossing), point_at, AddressOf(from), radius)) {
      const float share = TurnShare(off_front, At<float>(At<uint64_t>(context + kConstants) + kNoTurnFrom));
      const float point_side = 0.0f > point.z ? -1.0f : 1.0f;
      const float team_side = 0.0f > -At<float>(At<uint64_t>(context + 8) + kSideSign) ? -1.0f : 1.0f;
      float first = 0, second = 0, turned = 0;
      const float start = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, AddressOf(from), AddressOf(first),
                                                                AddressOf(crossing[point_side == team_side ? 1 : 0])));
      float start_kept = start;
      const float end = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, AddressOf(from), AddressOf(second),
                                                             AddressOf(crossing[At<int32_t>(ours + kSidePost) == 1 ? 0 : 1])));
      const float turn = Wrapped(end - start) * share;
      CallFromPesFrame<uint64_t>(s, pes_fn_140470D60, AddressOf(start_kept), AddressOf(turned), turn);
      At<Vec3>(out) = from;
      CallFromPesFrame<uint64_t>(s, pes_fn_140A8F7C0, out, AddressOf(turned), radius);
    }
  }
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14211C610, PlaceOnArc, 8, {s.gpr[1], 12})
