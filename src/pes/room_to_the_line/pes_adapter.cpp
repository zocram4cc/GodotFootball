// Between PES's match and room.hpp: how far the edge of the pitch is along a bearing (0x140A4DDC0).
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "room.hpp"

#define PES_FUNCTIONS(X) X(140439E50) X(140A8F7C0) X(140A90D30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x158;  // PES's stack below its caller's: what it calls runs there
// Where on it (and in its caller's room above) PES keeps what it lends out.
constexpr uint64_t kFar = 0x30, kMet = 0x40, kToEnd = 0x50, kFromEnd = 0x60, kCorners = 0x70, kEachCorner = 0x0C, kBearing = 0x170;

// (-, from, the bearing in xmm2) -> metres in xmm0, or -1
void Room(PesState& s) {
  namespace room = pes::room_to_the_line;
  const uint64_t entry = s.gpr[RSP], from = s.gpr[RDX], stack = entry - kFrame;
  const float asked = std::bit_cast<float>(uint32_t(s.xmm[2][0]));
  s.gpr[RSP] = stack;
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const float bearing = room::InACircle(asked), length = At<float>(field), width = At<float>(field + 4);
  const Vec3 corners[4] = {{length, 0, width}, {length, 0, -width}, {-length, 0, -width}, {-length, 0, width}};
  float to[4];
  for (int i = 0; i < 4; ++i) {
    const uint64_t corner = stack + kCorners + i * kEachCorner;
    At<Vec3>(corner) = corners[i];
    to[i] = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, stack + kBearing, from, corner));
  }
  float metres = -1;
  room::Point from_end{}, to_end{};
  if (room::EdgeFor(bearing, length, width, to[0], to[1], to[2], to[3], from_end, to_end)) {
    At<room::Point>(stack + kFromEnd) = from_end;
    At<room::Point>(stack + kToEnd) = to_end;
    At<Vec3>(stack + kFar) = At<Vec3>(from);
    At<float>(stack + kBearing) = room::InACircle(bearing);
    CallFromPesFrame(s, pes_fn_140A8F7C0, stack + kFar, stack + kBearing, 1000.0f);
    CallFromPesFrame(s, pes_fn_140A90D30, stack + kMet, stack + kFromEnd, stack + kToEnd, from, stack + kFar);
    if (!(0 > At<float>(stack + kMet + 4))) {
      const float x = At<float>(from) - At<float>(stack + kMet), z = At<float>(from + 8) - At<float>(stack + kMet + 8);
      metres = std::sqrt(z * z + x * x);
    }
  }
  s.gpr[RSP] = entry;
  s.xmm[0][0] = std::bit_cast<uint32_t>(metres), s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140A4DDC0, Room)
