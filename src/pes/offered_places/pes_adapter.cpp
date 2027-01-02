// Between PES's match and numbers.hpp: 0x140631DE0.
#include <algorithm>
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(141E5D4C0) X(14062D790) X(140A6C6D0) X(140A92C80) X(140A92D40) X(14043A0A0) X(14062F2B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::offered_places;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x118;  // PES's own stack below the return address: seven pushes and 0xE0
constexpr uint64_t kPitch = 0x2AA8, kHalfWidth = 0x04, kCtxSettings = 0x8, kCtxSide = 0x10, kTeamWay = 0x254;
constexpr uint64_t kTeamLineFar = 0x8758, kTeamLineMen = 0x8768, kTeamLineLimit = 0x876C, kTeamLineNear = 0x8770, kTeamStay = 0x87D0, kTeamStayRank = 0x87D4;
constexpr uint64_t kLineBytes = 20, kManNumber = 0x0, kManForward = 0x4, kManLine = 0x10, kManPlaces = 0x1C, kSettingsShift = 0x1C, kSettingsLimit = 0x80;

template <typename Result = void, typename... Arguments>
Result Ask(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  return CallFromPesFrame<Result>(s, function, arguments...);
}
const Vec3& Course(PesState& s, uint64_t motion, Vec3& out) {
  const float slowest = kPes.slowest_mps / Ask<float>(s, pes_fn_141E532D0);
  return At<Vec3>(Ask<uint64_t>(s, pes_fn_140A6C6D0, motion, AddressOf(out), slowest));
}

// How far the places move across, with the carrier running across.
float ShiftWithTheCarrier(PesState& s, uint32_t holder, uint64_t settings, uint8_t way) {
  const uint64_t motion = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), holder);
  Vec3 out{}, again{};
  Course(s, motion, out);
  const float from = kPes.percent / (Ask<float>(s, pes_fn_141E532D0) * kPes.across_from);
  const float full = kPes.percent / (Ask<float>(s, pes_fn_141E532D0) * kPes.across_full);
  const float across = std::abs(out.z);
  const float share = from >= across ? 0.0f : across >= full ? 1.0f : (across - from) / (full - from);
  float shift = Ask<float>(s, pes_fn_140A92C80, share * kPes.sine_degrees, 1.0f) * At<float>(settings + kSettingsShift);
  const Vec3& course = Course(s, motion, again);
  float bearing = 0;
  if (course.z != 0 || course.x != 0) {
    bearing = Ask<float>(s, pes_fn_140A92D40, course.x, course.z);
    if (0 > bearing) bearing += 6.2831855f;
    bearing *= 57.295776f;
  }
  const float turn = 0 > Ask<float>(s, pes_fn_14043A0A0, kPes.sine_degrees, bearing) ? 1.0f : -1.0f;  // PES's side for a number that is not one
  return shift * (turn * float(int8_t(way)));
}

void Places(PesState& s, uint64_t ctx, uint64_t man) {
  const uint32_t side = At<uint32_t>(ctx + kCtxSide);
  const uint64_t pitch = At<uint64_t>(Main() + kPitch);
  const uint64_t team = Ask<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t settings = Ask<uint64_t>(s, pes_fn_141E5D4C0, At<uint64_t>(ctx + kCtxSettings), kPes.settings);
  const float half_width = At<float>(pitch + kHalfWidth);
  const int32_t line = At<int32_t>(man + kManLine);
  const float deepest = Ask<float>(s, pes_fn_14062D790, ctx, man);
  const uint8_t way = At<uint8_t>(team + kTeamWay);
  const int32_t number = At<int32_t>(man + kManNumber);
  const uint32_t holder = Ask<uint32_t>(s, pes_fn_140A627E0, At<uint64_t>(ctx), 0);
  const float shift = holder < kPlayers ? ShiftWithTheCarrier(s, holder, settings, way) : 0.0f;

  const float limit_line = At<float>(team + kTeamLineLimit);
  const uint8_t men = At<uint8_t>(team + int64_t(line) * kLineBytes + kTeamLineMen);
  const float far_line = At<float>(team + kTeamLineFar);
  const int32_t stay = At<int32_t>(team + int64_t(number) * 8 + kTeamStay);
  const uint8_t rank = At<uint8_t>(team + int64_t(number) * 8 + kTeamStayRank);
  const float inside = half_width - float(kPes.from_the_side);
  const float near_line = At<float>(team + kTeamLineNear);
  const float between = (far_line - near_line) * kPes.offside_percent / kPes.percent + near_line;
  // PES's minss keeps the second of two that cannot be ordered: std::min with the line first.
  const float behind_man = std::min(between, float(int8_t(way)) * At<float>(man + kManForward) - kPes.behind_him);

  for (int nth = 0; nth < 2; ++nth) {
    Vec3 out{};
    const Vec3& offered = At<Vec3>(Ask<uint64_t>(s, pes_fn_14062F2B0, AddressOf(out), ctx, man, uint8_t(nth == 0)));
    float along = offered.x;
    const float up = offered.y;
    float across = offered.z + shift;
    if (std::abs(across) > inside) across = inside * (0 <= across ? 1.0f : -1.0f);
    if (deepest > along) along = deepest;
    if (At<int32_t>(man + kManLine) == kPes.limited_line) {
      const uint64_t again = Ask<uint64_t>(s, pes_fn_141E5D4C0, At<uint64_t>(ctx + kCtxSettings), kPes.settings);
      const float limit = limit_line + At<float>(again + kSettingsLimit);
      if (along > limit) along = limit;
    }
    if (stay == line && line == kPes.stepped_line) {
      if (nth == 0 ? rank == 0 : int(rank) == int(men) - 1) along += kPes.end_step;
      if (behind_man > along) along = behind_man;
    }
    At<Vec3>(man + kManPlaces + nth * sizeof(Vec3)) = Vec3{along, up, across};
  }
}

void OfferPlaces(PesState& s) {
  const uint64_t ctx = s.gpr[1], man = s.gpr[2], stack = s.gpr[4];
  s.gpr[4] = stack - kFrame;
  Places(s, ctx, man);
  s.gpr[4] = stack;
}

}  // namespace

PES_REPLACE(140631DE0, OfferPlaces, {s.gpr[2] + 0x1C, 0x18}, {s.gpr[4] + 0x18, 8, true})
