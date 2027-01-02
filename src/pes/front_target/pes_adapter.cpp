// Between PES's match and front.hpp: 0x142135230.
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "front.hpp"

#define PES_FUNCTIONS(X) X(140A714E0) X(142124F90) X(142134A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::front_target;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x88;  // PES's own stack below the return address: three pushes and 0x70
constexpr uint64_t kWho = 0x0, kTeamsOfThought = 0x8, kWhoSide = 0x8, kWhoWay = 0x14, kCountOfSide = 0xB0, kHeight = 0x31;
constexpr uint32_t kNobodyIs = 255;

template <typename Result, typename... Arguments>
Result Ask(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  return CallFromPesFrame<Result>(s, function, arguments...);
}
float PlaceX(PesState& s, uint32_t player) { return At<Vec3>(Ask<uint64_t>(s, pes_fn_140A48A10, Main(), player) + kMotionPosition).x; }
float Height(PesState& s, uint32_t player) {
  const uint64_t gifts = Ask<uint64_t>(s, pes_fn_14124DAD0, Ask<uint64_t>(s, pes_fn_140A489F0, Main(), player));
  return float(At<uint8_t>(gifts + kHeight)) / kPes.centimetres;
}

uint32_t FrontTarget(PesState& s, uint64_t thought) {
  const uint64_t who = At<uint64_t>(thought + kWho);
  const float way = At<float>(who + kWhoWay);
  const uint32_t me = At<uint32_t>(who);
  const int32_t side = At<int32_t>(who + kWhoSide);
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(thought + kTeamsOfThought) + kTeamsAnalysis);
  const uint64_t list = Ask<uint64_t>(s, pes_fn_140A714E0, analysis, int32_t(way));
  const int32_t now_side = At<int32_t>(At<uint64_t>(thought + kWho) + kWhoSide);
  if (now_side >= 2 || At<uint8_t>(list + now_side + kCountOfSide) <= 1) return kNobodyIs;
  uint32_t best = At<uint32_t>(side < 2 ? list + int64_t(side) * 88 : list);
  if (best >= kPlayers) return kNobodyIs;
  const float front_x = PlaceX(s, best);
  if (best == me) return kNobodyIs;
  float tallest = Height(s, best);
  uint8_t looked = 1;
  if (uint8_t(Ask<uint64_t>(s, pes_fn_142124F90, list, side)) <= looked) return best;
  const uint64_t first = Ask<uint64_t>(s, pes_fn_142134A10, list, side, 0);
  for (uint32_t nth = 1;;) {
    const uint32_t him = At<uint32_t>(first);  // PES's bug: never the next one
    if (him != me) {
      if (IsFarBehind(front_x, PlaceX(s, him), way)) break;
      const float height = Height(s, him);
      if (!(height <= tallest)) {
        best = him;
        tallest = height;
      }
    }
    ++nth;
    if (!(int32_t(nth) < int32_t(uint8_t(Ask<uint64_t>(s, pes_fn_142124F90, list, side))))) break;
  }
  return best;
}

void RunFrontTarget(PesState& s) {
  const uint64_t thought = s.gpr[2], stack = s.gpr[4];
  s.gpr[4] = stack - kFrame;
  const uint32_t target = FrontTarget(s, thought);
  s.gpr[4] = stack;
  s.gpr[0] = target;
}

}  // namespace

PES_REPLACE_ANSWERS(142135230, RunFrontTarget, 4)
