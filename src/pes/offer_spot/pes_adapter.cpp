// The search of 0x14059F250 against PES's match. Only this file knows PES's calling convention and addresses.
#include <cmath>

#include "../ball_flight/pes_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

// PES's functions this calls.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A48A10) X(140A48A30) X(140A92D40) X(140A8F7C0) X(140A62780) X(140A7C260) X(140A7C4F0) X(140A77960) X(140A781E0) X(140A777A0) \
  X(140A4F720) X(140A4FEA0) X(140A4FBC0) X(1403FB5B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

namespace offer = pes::offer_spot;
using namespace pes::shape;
using pes::At;
using pes::CallFromPesFrame;
using pes::ball_flight::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// PES's stack here, from its rsp.
constexpr uint64_t kDepth = 0x2D8, kWay = 0x50, kScratch = 0x54, kPlace = 0x58, kNearEnd = 0x80, kFarEnd = 0x90, kWanted = 0xA0;
// A list of map cells: 128 in the frame, more in the heap.
constexpr uint64_t kCells = 0xC0, kCellsCount = 0x1C0, kCellsMore = 0x1C8, kCellsMoreEnd = 0x1D0;
constexpr int kInFrame = 128, kColumns = 104;

// (what the choice knows, a man, out: the point the ways lead past, out: the place): al, was one found
void PlaceToOffer(PesState& s) {
  const uint64_t knows = s.gpr[RCX];
  const int man = int32_t(s.gpr[RDX]);
  const uint64_t aim_at = s.gpr[R8], found_at = s.gpr[R9];
  constexpr uint64_t kKnows = 0x18, kBallSpot = 0x2482C, kMaps = 0x78, kMapBytesOfSide = 7088;
  constexpr uint64_t kBodyPosition = 0x55C, kTeamHeadingNow = 0x250;
  const uint64_t entry = s.gpr[RSP], base = entry - kDepth;
  s.gpr[RSP] = base;
  const auto& n = offer::kNumbers;

  const uint32_t side = man >= 11 && man < 22 ? 1 : 0;
  const uint32_t opponents = side ^ 1;
  const uint64_t own_at = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(man)) + kBodyPosition;
  const Vec3& own = At<Vec3>(own_at);
  const uint64_t ball_at = At<uint64_t>(knows + kKnows) + kBallSpot;
  const Vec3& ball = At<Vec3>(ball_at);

  const auto bearing = [&](float from_x, float from_z, float to_x, float to_z) -> float {
    if (to_z == from_z && to_x == from_x) return 0;
    float angle = CallFromPesFrame<float>(s, pes_fn_140A92D40, to_x - from_x, to_z - from_z);
    if (angle < 0) angle += 6.2831854820251465f;
    return angle * 57.2957763671875f;
  };
  const auto along = [&](uint64_t point_at, float metres) { CallFromPesFrame<void>(s, pes_fn_140A8F7C0, point_at, base + kWay, metres); };

  Vec3 aim = ball;
  aim.z += (0 > ball.z - own.z ? -1.0f : 1.0f) * n.aside_of_the_ball;
  const float to_aim = bearing(own.x, own.z, aim.x, aim.z);
  At<Vec3>(aim_at) = aim;
  At<float>(base + kScratch) = offer::Circle(to_aim);
  CallFromPesFrame<void>(s, pes_fn_140A8F7C0, aim_at, base + kScratch, n.beyond);
  At<float>(found_at + 4) = -1.0f;  // none yet

  const float to_beyond = bearing(own.x, own.z, At<Vec3>(aim_at).x, At<Vec3>(aim_at).z);
  const float team_heading = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamHeadingNow);
  CallFromPesFrame<void>(s, pes_fn_140A62780, base + kWanted, knows, opponents);
  float& way = At<float>(base + kWay);
  way = offer::Circle(to_beyond);

  const uint64_t map = At<uint64_t>(knows + kKnows) + kMaps + opponents * kMapBytesOfSide;
  CallFromPesFrame<void>(s, pes_fn_140A7C260, base + kCells);
  float best = n.farthest_wanted_squared;

  for (int k = 0; k < n.ways; ++k) {
    way = offer::Circle(way + n.turn_step);
    if (!offer::NearTheTeamsHeading(way, team_heading)) continue;
    CallFromPesFrame<void>(s, pes_fn_140A7C4F0, base + kCells);
    At<Vec3>(base + kNearEnd) = own;
    along(base + kNearEnd, n.nearest);
    At<Vec3>(base + kFarEnd) = own;
    along(base + kFarEnd, n.farthest);
    CallFromPesFrame<void>(s, pes_fn_140A77960, map, base + kCells, base + kNearEnd, base + kFarEnd);
    CallFromPesFrame<void>(s, pes_fn_140A781E0, map, base + kCells, base + kCells, uint8_t{100});
    At<Vec3>(base + kPlace) = {0, 0, 0};

    for (uint16_t i = 0;; ++i) {
      const uint64_t more = At<uint64_t>(base + kCellsMore), more_end = At<uint64_t>(base + kCellsMoreEnd);
      const int count = more == more_end ? At<int32_t>(base + kCellsCount) : int32_t((int64_t(more_end - more) >> 1) + kInFrame);
      if (int(i) >= count) break;
      const int cell = i < kInFrame ? At<int16_t>(base + kCells + 2 * i) : At<int16_t>(more + 2 * (i - kInFrame));
      CallFromPesFrame<void>(s, pes_fn_140A777A0, map, base + kPlace, cell % kColumns, cell / kColumns);
      const Vec3& place = At<Vec3>(base + kPlace);

      const float bz = place.z - ball.z, bx = place.x - ball.x, from_ball = bz * bz + bx * bx;
      if (n.ball_too_close_squared > from_ball) continue;
      if (CallFromPesFrame<bool>(s, pes_fn_140A4F720, knows, base + kPlace, opponents, n.opponent_too_close, uint8_t{0}, uint16_t{0})) continue;
      const float length = std::sqrt(from_ball);
      const float pass_way = bearing(ball.x, ball.z, place.x, place.z);
      if (CallFromPesFrame<bool>(s, pes_fn_140A4FEA0, knows, opponents, ball_at, pass_way, n.pass_cone, length, 0.0f, uint8_t{1})) continue;
      const float ox = own.x - place.x, oz = own.z - place.z, own_length = std::sqrt(oz * oz + ox * ox);
      At<float>(base + kScratch) = n.own_way_wide;
      if (CallFromPesFrame<bool>(s, pes_fn_140A4FBC0, knows, opponents, own_at, base + kWay, base + kScratch, own_length + n.own_way_beyond, 0.0f,
                                 uint8_t{1}, 0))
        continue;
      const Vec3& wanted = At<Vec3>(base + kWanted);
      const float wx = place.x - wanted.x, wz = place.z - wanted.z, off = wz * wz + wx * wx;
      if (!(best > off)) continue;
      At<Vec3>(found_at) = place;
      best = off;
    }
  }

  const bool found = !(0 > At<float>(found_at + 4));
  if (const uint64_t more = At<uint64_t>(base + kCellsMore)) {
    At<int32_t>(base + kScratch) = 2;
    CallFromPesFrame<void>(s, pes_fn_1403FB5B0, base + kScratch, more);
  }
  s.gpr[RSP] = entry;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(found);
}

}  // namespace

PES_REPLACE_ANSWERS(14059F250, PlaceToOffer, 1, {s.gpr[R8], 12}, {s.gpr[R9], 12})
