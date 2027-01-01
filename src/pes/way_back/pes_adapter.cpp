// How much a man belongs back (0x1406213B0), read from and written to PES's memory. See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

void pes_fn_140A63880(PesState& s);
void pes_fn_140A48A30(PesState& s);
void pes_fn_140A48A10(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::way_back::kNumbers;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kFrameBytes = 0x48, kContextMatchAi = 0x0, kContextSide = 0x10;
constexpr uint64_t kMatchOfMain = 0x270, kMatchPhase = 0x1554, kBodyPlace = 0x55C, kTeamForward = 0x254;
constexpr uint64_t kTeamManPlaces = 0x4B4C, kPlaceBytes = 12, kPitch = 0x2AA8, kPitchHalfLength = 0x18;

// (what the manager handed out, whose place, the man, the score) -> the score raised to his
void RaiseByTheWayBack(PesState& s) {
  const uint64_t context = s.gpr[RCX], score_at = s.gpr[R9];
  const uint32_t whose = uint32_t(s.gpr[RDX]), player = uint32_t(s.gpr[R8]);
  if (At<int32_t>(At<uint64_t>(Main() + kMatchOfMain) + kMatchPhase) != kNumbers.match_phase) return;
  s.gpr[RSP] -= kFrameBytes;
  if (!CallFromPesFrame<bool>(s, pes_fn_140A63880, At<uint64_t>(context + kContextMatchAi))) {
    const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(context + kContextSide));
    const float way = float(At<int8_t>(team + kTeamForward));
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
    const float x = At<float>(body + kBodyPlace);
    const float half_length = At<float>(At<uint64_t>(Main() + kPitch) + kPitchHalfLength);
    const float deep = pes::way_back::Deep(x * way, half_length);
    const uint32_t slot = whose < uint32_t(kPlayers) ? whose % kTeamSize : 0;
    const float behind = pes::way_back::BehindHisPlace(x, At<float>(team + kTeamManPlaces + kPlaceBytes * slot), way);
    const float score = (deep > behind ? deep : behind) * kNumbers.score_full;
    if (!(At<float>(score_at) > score)) At<float>(score_at) = score;
  }
  s.gpr[RSP] += kFrameBytes;
}

}  // namespace

PES_REPLACE(1406213B0, RaiseByTheWayBack, {s.gpr[R9], sizeof(float)})
