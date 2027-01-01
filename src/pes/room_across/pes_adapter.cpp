// How much room a man has across (0x140597BD0), read from PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140A4E720(PesState& s);
void pes_fn_140A48A10(PesState& s);
void pes_fn_140A62850(PesState& s);
void pes_fn_140507740(PesState& s);
void pes_fn_140A4C720(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::room_across::kNumbers;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;

enum { RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kFrameBytes = 0x108, kAnalysisOfMatchAi = 0x18, kBodyPlace = 0x55C, kTeamWayFaced = 0x250, kTeamForward = 0x254;
constexpr uint64_t kListEntryBytes = 8;

float Reckon(PesState& s, uint64_t match_ai, uint32_t player) {
  const uint32_t side = int32_t(player) > 10 && int32_t(player) < kPlayers;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  if (CallFromPesFrame<bool>(s, pes_fn_140A4E720, match_ai, player, At<float>(team + kTeamWayFaced), kNumbers.pressed_angle_deg,
                             kNumbers.pressed_reach_m, uint8_t(0), uint8_t(0), 0.0f))
    return 0.0f;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const uint8_t forward = At<uint8_t>(team + kTeamForward);
  const uint64_t analysis = At<uint64_t>(match_ai + kAnalysisOfMatchAi);
  const uint32_t marker = CallFromPesFrame<uint32_t>(s, pes_fn_140A62850, match_ai, player);
  const uint64_t list = CallFromPesFrame<uint64_t>(s, pes_fn_140507740, analysis, player);  // his list: each side's players, by distance

  float room = 1.0f;
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t theirs = side < 2 ? side ^ 1 : 0;
    const uint64_t entry = theirs < 2 ? list + kListEntryBytes * (kTeamSize * theirs + k) : list;
    const uint32_t other = At<uint32_t>(entry);
    if (other >= uint32_t(kPlayers)) continue;
    const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), other);
    const float across = std::fabs(At<float>(his + kBodyPlace + 8) - At<float>(body + kBodyPlace + 8));
    const float margin = other != marker ? kNumbers.ahead_margin_m : kNumbers.marker_margin_m;
    if (across > kNumbers.counted_m) continue;
    if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, At<float>(body + kBodyPlace), At<float>(his + kBodyPlace), forward, margin)) continue;
    const float here = pes::room_across::Room(across);
    if (here < room) room = here;
  }
  return room;
}

// (the match's AI, the man) -> his room across, 0 to 1
void RoomAcross(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kFrameBytes;
  const float room = Reckon(s, match_ai, player);
  s.gpr[RSP] += kFrameBytes;
  s.set_x_f32(0, room);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140597BD0, RoomAcross)
