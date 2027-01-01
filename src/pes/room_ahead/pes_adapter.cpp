// Between PES's match and room.hpp: 0x140A4DDC0 (unused, the point, the way in degrees) answers a float.
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "room.hpp"

#define PES_FUNCTIONS(X) X(140439E50) X(140A8F7C0) X(140A90D30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::room_ahead;
using pes::At;
using pes::CallFromPesFrame;

enum { RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x158;  // PES's stack below its caller's; its points lie there
constexpr uint64_t kFar = 0x30, kMet = 0x40, kTo = 0x50, kFrom = 0x60, kCorners = 0x70, kScratch = 0x170;

void RoomAheadReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], point = s.gpr[RDX], frame = entry - kFrame;
  float way = s.x_f32(2);
  s.gpr[RSP] = frame;
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  way = WithinATurn(way);
  const float half_length = At<float>(field), half_width = At<float>(field + 4);
  const Point corners[4] = {{half_length, 0.f, half_width}, {half_length, 0.f, -half_width},
                            {-half_length, 0.f, -half_width}, {-half_length, 0.f, half_width}};
  float to[4];
  for (int k = 0; k < 4; ++k) At<Point>(frame + kCorners + k * sizeof(Point)) = corners[k];
  for (int k = 0; k < 4; ++k)
    to[k] = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, frame + kScratch, point, frame + kCorners + k * sizeof(Point)));
  float room = kNumbers.none;
  Line side;
  if (SideAhead(way, {to[0], to[1], to[2], to[3]}, half_length, half_width, side)) {
    At<Point>(frame + kFrom) = side.from;
    At<Point>(frame + kTo) = side.to;
    At<Point>(frame + kFar) = At<Point>(point);
    At<float>(frame + kScratch) = WithinATurn(way);
    CallFromPesFrame(s, pes_fn_140A8F7C0, frame + kFar, frame + kScratch, kNumbers.far_m);
    CallFromPesFrame(s, pes_fn_140A90D30, frame + kMet, frame + kFrom, frame + kTo, point, frame + kFar);
    const Point& met = At<Point>(frame + kMet);
    if (!(0.f > met.y)) {
      const float z = At<Point>(point).z - met.z, x = At<Point>(point).x - met.x;
      room = std::sqrt(z * z + x * x);
    }
  }
  s.gpr[RSP] = entry;
  s.set_x_f32(0, room);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140A4DDC0, RoomAheadReplaced)
