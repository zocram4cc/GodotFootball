// PES's 0x14059FD70: (the match's AI, a running man) -> yes or no.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "served.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A401C0) X(141E532D0) X(140A4C9A0) X(140A627E0) X(140A48A10) X(14043A0A0) X(140A4E720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::runner_served;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainPitch = 0x2AA8, kBoxHalfWidth = 0x1C, kAnalysisOfMatchAi = 0x18, kLines = 0x44, kLineBytes = 0x14;
constexpr uint64_t kTeamStates = 0xA2A0, kHistory = 0xA2CC, kHistoryBytes = 0x34, kSince = 4, kNow = 8, kConcept = 0xB748, kNotes = 0x28C,
                   kNoteBytes = 0x40, kForward = 0x250, kFacing = 0x554, kPlaceX = 0x55C, kPlaceZ = 0x564;

bool Served(PesState& s, uint64_t match_ai, uint32_t man) {
  const int group = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), group);
  const int slot = man <= 21 ? int(man % 11) : 0;
  if (At<uint32_t>(team + kTeamStates + 4 * slot) - kSecondLine > kCounter - kSecondLine) return false;
  const uint64_t entry = CallFromPesFrame<uint64_t>(s, pes_fn_140A401C0, team + kHistory + kHistoryBytes * slot, 0);
  const uint32_t lasted = At<uint32_t>(entry + kNow) - At<uint32_t>(entry + kSince);
  const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  if (lasted < uint32_t(int64_t(fps * kRunUnderWay_s + 0.5f))) return false;
  if (At<uint32_t>(team + kConcept + 4 * slot) != kNoConcept) return false;
  if (At<int32_t>(team + kNotes + kNoteBytes * slot) == kNoteBarred) return false;
  if (!CallFromPesFrame<bool>(s, pes_fn_140A4C9A0, match_ai, man, kRunnerMargin)) return false;
  const uint32_t holder = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, match_ai, 0);
  if (holder > 21) return false;
  const uint64_t holders = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), holder);
  if (!CallFromPesFrame<bool>(s, pes_fn_140A4C9A0, match_ai, holder, kHolderMargin)) return false;

  const float forward = At<float>(team + kForward);
  const float facing = At<float>(holders + kFacing);
  if (std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, forward, facing)) > kHolderFacing_deg) return false;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man);
  const float holder_z = At<float>(holders + kPlaceZ), z = At<float>(body + kPlaceZ);
  const uint64_t pitch = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPitch);
  // Not a man further out than the ball on its own side and past the box's width.
  if (std::fabs(z) > std::fabs(holder_z)) {
    const float his = 0.0f > z ? -1.0f : 1.0f, balls = 0.0f > holder_z ? -1.0f : 1.0f;
    if (his == balls && std::fabs(z) > At<float>(pitch + kBoxHalfWidth)) return false;
  }
  const int other = group ^ 1;
  const float line = At<float>(At<uint64_t>(match_ai + kAnalysisOfMatchAi) + kLines + kLineBytes * other);
  const float width = FrontWidth(std::fabs(At<float>(holders + kPlaceX) - line));
  if (CallFromPesFrame<bool>(s, pes_fn_140A4E720, match_ai, holder, forward, kFrontLength, width, 0, 1, 0.0f)) return false;
  return !CallFromPesFrame<bool>(s, pes_fn_140A4E720, match_ai, holder, forward, kRoundLength, kRoundWidth, 0, 1, 0.0f);
}

void RunnerServed(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x98;
  const bool yes = Served(s, match_ai, man);
  s.gpr[RSP] += 0x98;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(14059FD70, RunnerServed, 1)
