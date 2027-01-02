// 0x140632C70 (rcx the context, rdx the team, r8d one man, r9d another): is the first already there for the second? Within 2.5 m yes, beyond 14 m
// no; between, he must stand in a wedge from the second toward the side's goal direction (or away, or toward 0x140587E20's).
// UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X) X(1415A1780) X(140A714C0) X(140587E20) X(140A4DB20) X(140A48A10) X(140A53DA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kContextSide = 0x10, kTeamForward = 0x254, kTeamMode = 0x6EC, kNearOfMan = 0x22E4C,
                   kNearBytes = 0xC8, kPlaceOfMan = 0xB2, kSquared = 4, kBodyPlace = 0x55C;
constexpr float kClose_m = 2.5f, kFar_m = 14.0f, kNearSquared = 400.0f, kWedge_deg = 140.0f, kWedge_m = 11.0f;
constexpr uint64_t kStack = 0x98;

// The squared distance a list of the analysis keeps for a man.
float Listed(uint64_t list, int32_t man) {
  if (uint32_t(man) >= kPlayers) return 0.0f;
  const uint32_t from = man < kTeamSize ? 0 : kTeamSize;
  return At<float>(list + 8 * uint64_t(At<uint8_t>(list + man + kPlaceOfMan) + from) + kSquared);
}

bool There(PesState& s, uint64_t context, uint64_t team, int32_t one, int32_t other) {
  const uint64_t matchAi = At<uint64_t>(context);
  const uint64_t analysis = At<uint64_t>(matchAi + kAnalysisOfMatchAi);
  const uint64_t nearest = analysis + (other < int32_t(kPlayers) ? int64_t(other) * int64_t(kNearBytes) + kNearOfMan : kNearOfMan);
  const float apart = CallFromPesFrame<float>(s, pes_fn_1415A1780, Listed(nearest, one));
  if (kClose_m > apart) return true;
  if (apart > kFar_m) return false;

  const uint8_t forwardByte = At<uint8_t>(team + kTeamForward);
  const int8_t forward = int8_t(forwardByte);
  const float squared = Listed(CallFromPesFrame<uint64_t>(s, pes_fn_140A714C0, analysis, forwardByte), other);
  const int32_t mode = At<int32_t>(team + kTeamMode);
  float direction = 0.0f;
  if (mode == 0) {
    direction = forward > 0 ? 180.0f : 0.0f;
  } else if (mode == 1) {
    direction = forward > 0 ? 0.0f : 180.0f;
  } else if (kNearSquared > squared) {
    direction = CallFromPesFrame<float>(s, pes_fn_140587E20, analysis, At<uint8_t>(context + kContextSide), other);
    if (0.0f > direction) direction += 360.0f;
    else if (direction >= 360.0f) direction += -360.0f;
  } else {
    float out[2] = {};
    direction = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A4DB20, AddressOf(out), forwardByte));
  }
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), other);
  return CallFromPesFrame<bool>(s, pes_fn_140A53DA0, matchAi, one, body + kBodyPlace, direction, kWedge_deg, kWedge_m, 0.0f);
}

void Between(PesState& s) {
  const uint64_t context = s.gpr[RCX], team = s.gpr[RDX], entry = s.gpr[RSP];
  const int32_t one = int32_t(s.gpr[R8]), other = int32_t(s.gpr[R9]);
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = There(s, context, team, one, other);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140632C70, Between, 1)
