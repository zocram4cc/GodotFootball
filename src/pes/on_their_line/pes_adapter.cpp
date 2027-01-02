// Between PES's match and run.hpp: 0x14060D4D0(match ai, player, out).
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "run.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140A71560) X(140A71260) X(140A7B2C0) X(140A71990) X(140A92D40) X(1405A3080) X(140A63950)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::on_their_line;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kContextAnalysis = 0x18, kAnalysisBallAcross = 0x24834, kAnalysisLine = 0x44, kAnalysisRanks = 0x25378;
constexpr uint64_t kBodyPosition = 0x55C, kTeamDirection = 0x254, kTeamPlaces = 0x46EC, kPlaceBytes = 12;
constexpr uint64_t kMainField = 0x2AA8, kFieldHalfWidth = 0x04;  // INF

bool Find(PesState& s, uint64_t context, int32_t player, uint64_t out) {
  const Numbers& n = kPes;
  const uint64_t spot = s.gpr[RSP] + 0x58;  // in PES's stack frame
  const int side = (player >= 11 && player < 22) ? 1 : 0;
  const uint64_t analysis = At<uint64_t>(context + kContextAnalysis);
  const int opposite = side ^ 1;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const float half_width = At<float>(At<uint64_t>(Main() + kMainField) + kFieldHalfWidth);
  const uint64_t me_at = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player) + kBodyPosition;
  const Vec3& me = At<Vec3>(me_at);
  const uint8_t own = CallFromPesFrame<uint8_t>(s, pes_fn_140A71560, half_width, me_at);
  const Lanes lanes = LanesFor(own, me.z > At<float>(analysis + kAnalysisBallAcross));
  const uint64_t angles = CallFromPesFrame<uint64_t>(s, pes_fn_140A71260, analysis, At<uint8_t>(team + kTeamDirection));
  const float faces = Wrapped(At<float>(angles + uint64_t(int64_t(player)) * 4) + n.behind_him);

  float best_off = 10000;
  uint8_t best_rank = 0;
  bool found = false;
  uint8_t lane = lanes.first;
  if (lane > lanes.last) return false;
  do {
    const uint8_t rank = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A7B2C0, analysis + kAnalysisRanks, opposite, uint32_t(lane)));
    const float across = CallFromPesFrame<float>(s, pes_fn_140A71990, half_width, uint32_t(lane));
    At<uint32_t>(spot + 4) = 0;
    At<float>(spot) = At<float>(analysis + uint64_t(opposite) * 20 + kAnalysisLine);
    At<float>(spot + 8) = across;
    ++lane;
    const float x = At<float>(spot), z = At<float>(spot + 8);
    float way = 0;
    if (!(z == me.z && x == me.x)) {
      float radians = CallFromPesFrame<float>(s, pes_fn_140A92D40, x - me.x, z - me.z);
      constexpr float kTurn = 6.2831854820251465f, kPerRadian = 57.2957763671875f;
      if (0.0f > radians) radians += kTurn;
      way = radians * kPerRadian;
    }
    const float off = Off(faces, way);
    if (CallFromPesFrame<bool>(s, pes_fn_1405A3080, context, player, spot, 1, 1)) continue;
    if (CallFromPesFrame<bool>(s, pes_fn_140A63950, context, side, n.told, player)) {
      const uint32_t number = uint32_t(player) <= 21 ? uint32_t(player) % 11 : 0;
      const uint64_t shape = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
      const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
      const float place = At<float>(shape + kTeamPlaces + uint64_t(number) * kPlaceBytes);
      const float wanted = float(At<int8_t>(again + kTeamDirection)) * At<float>(spot + 8);
      if (!(n.lane > float(std::abs(double(place - wanted))))) continue;
    }
    found = true;
    if (!IsBetter(off, rank, best_off, best_rank)) continue;
    best_rank = rank;
    best_off = off;
    At<Vec3>(out) = At<Vec3>(spot);
  } while (lane <= lanes.last);
  return found;
}

void RunsOntoTheLine(PesState& s) {
  const uint64_t context = s.gpr[RCX], out = s.gpr[R8];
  const int32_t player = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x148;  // PES's stack at its calls
  const bool answer = Find(s, context, player, out);
  s.gpr[RSP] += 0x148;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(14060D4D0, RunsOntoTheLine, 1, {s.gpr[R8], 12})
