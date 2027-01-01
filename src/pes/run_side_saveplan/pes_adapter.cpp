// Between PES's match and side.hpp: 0x140695550(match ai, man, side), which may turn *side over.
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "side.hpp"

#define PES_FUNCTIONS(X) X(140A627E0) X(140A48A10) X(1404C8EA0) X(140A48A30) X(140A6E6B0) X(140A76240) X(140439EF0) X(141E532D0) X(140458740) X(14043A0A0) X(140A4E720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::run_side;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kContextAnalysis = 0x18, kTeamWay = 0x250, kTeamDirection = 0x254, kMainField = 0x2AA8, kBodyPosition = 0x55C, kBodyAcross = 0x564;

void Choose(PesState& s, uint64_t context, int32_t man, uint64_t side_out) {
  const Numbers& n = kPes;
  const int team_side = (man >= 11 && man < 22) ? 1 : 0;
  const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, context, 0);
  if (carrier > 21) return;
  const uint64_t me = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), carrier);
  const float mine = At<float>(me + kBodyAcross);
  const float end = At<float>(At<uint64_t>(Main() + kMainField));
  if (!IsOutsideTheCarrier(mine, At<float>(his + kBodyAcross), end)) return;
  if (n.apart_squared > CallFromPesFrame<float>(s, pes_fn_1404C8EA0, At<uint64_t>(context + kContextAnalysis), man, carrier)) return;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), team_side);
  const float turned = float(At<int8_t>(team + kTeamDirection)) * At<float>(side_out);
  if (!RunsOnHisOwnSide(At<float>(me + kBodyAcross), turned)) return;
  const float way = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), team_side) + kTeamWay);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), carrier);
  float course;
  if (CallFromPesFrame<uint8_t>(s, pes_fn_140A6E6B0, body) > 1) {
    const uint64_t point = CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, body);
    course = CallFromPesFrame<float>(s, pes_fn_140439EF0, his + kBodyPosition, point);
  } else {
    constexpr float kKmhPerMetreASecond = 0.6944444f;
    course = CallFromPesFrame<float>(s, pes_fn_140458740, body, kKmhPerMetreASecond / CallFromPesFrame<float>(s, pes_fn_141E532D0));
  }
  if (float(std::abs(double(CallFromPesFrame<float>(s, pes_fn_14043A0A0, way, course)))) > n.carrier_off) return;
  const float angle = Wrapped(At<float>(side_out) * n.run_angle + Wrapped(way));
  if (CallFromPesFrame<bool>(s, pes_fn_140A4E720, context, man, angle, n.room_half, n.room_far, 0, 0, 0.0f)) At<float>(side_out) = At<float>(side_out) * -1.0f;
}

void ChoosesHisSide(PesState& s) {
  const uint64_t context = s.gpr[RCX], side_out = s.gpr[R8];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x98;  // PES's stack at its calls
  Choose(s, context, man, side_out);
  s.gpr[RSP] += 0x98;
}

}  // namespace

PES_REPLACE(140695550, ChoosesHisSide, {s.gpr[R8], 4})
