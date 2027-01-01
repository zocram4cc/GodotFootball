// Between PES's match and weight.hpp: 0x142139410(-, side, place, curve), a float.
#include <bit>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "weight.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(142139650)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::forward_weight;
using pes::At;
using pes::CallFromPesFrame;

enum { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kTeamDirection = 0x254, kMainField = 0x2AA8, kFieldBoxLine = 0x18;
constexpr uint64_t kCurveFull = 0x5C8, kCurveStart = 0x5D4, kCurveSpan = 0x5E0, kCurveScale = 0x5E4;  // names INF

float Weight(PesState& s, uint32_t side, uint64_t place, uint64_t curve) {
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const float full = At<float>(curve + kCurveFull), across = At<float>(place + 8);
  const float scaled = full * At<float>(curve + kCurveScale);
  const float direction = float(At<int8_t>(team + kTeamDirection));
  const auto least = [&] { return CallFromPesFrame<float>(s, pes_fn_142139650, curve, across); };  // how far up it begins, by how wide
  const float begins = least() * At<float>(curve + kCurveScale);
  const float left = scaled - begins;
  const float span = 0.0f > left ? 0.0f : left;

  float part = 1;
  if (!(span == 0.0f)) {
    const float up = direction * At<float>(place);
    part = (up - least() * direction) / span;
  }
  float rest = 1;
  const float over = At<float>(curve + kCurveSpan);
  if (!(over == 0.0f)) rest = (scaled - least() * At<float>(curve + kCurveScale)) / over;

  const float from = From(At<float>(curve + kCurveStart), direction, At<float>(field));
  const float to = To(full, direction, At<float>(field + kFieldBoxLine));
  const float along = Along(direction * At<float>(place), from, to);
  return along * along * part * rest;
}

void WeighsIt(PesState& s) {
  const uint32_t side = uint32_t(s.gpr[RDX]);
  const uint64_t place = s.gpr[R8], curve = s.gpr[R9];
  s.gpr[RSP] -= 0x88;
  const float weight = Weight(s, side, place, curve);
  s.gpr[RSP] += 0x88;
  s.xmm[0][0] = std::bit_cast<uint32_t>(weight);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(142139410, WeighsIt, {s.gpr[R8], 12})
