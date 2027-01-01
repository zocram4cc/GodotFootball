// PES's 0x14052A700: (the match's AI, a side) -> is the other side's man kicking, or no more than 0.2 s past the motion's mark?
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A627E0) X(140A48A30) X(140A3E190) X(140A62EA0) X(140A48910) X(140A6E320) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kEventsOfMatchAi = 0xE0, kEventKind = 0x00, kEventSide = 0x04, kTeamsMan = 0x78,
                   kMotion = 0x01, kMotionFrame = 0x1A, kMotionMark = 0x1C;
constexpr float kAfter_s = 0.2f;

// Kinds of the latest ball event after which its man is asked when nobody has the ball (OPEN their names).
bool IsAsked(int32_t kind) { return (kind >= 1 && kind <= 3) || kind == 0x10; }

bool Kicking(PesState& s, uint64_t match_ai, int side) {
  uint32_t man = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, match_ai, 0);
  if (man > 21) {
    const int other = uint32_t(side) <= 1 && side == 0 ? 1 : 0;
    man = At<uint32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), other) + kTeamsMan);
    if (man > 21) {
      const uint64_t events = At<uint64_t>(match_ai + kEventsOfMatchAi);
      const auto latest = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0); };
      if (IsAsked(At<int32_t>(latest() + kEventKind)) && At<int32_t>(latest() + kEventSide) != side)
        man = CallFromPesFrame<uint32_t>(s, pes_fn_140A62EA0, match_ai, At<uint64_t>(latest() + kEventSide));
    }
  }
  if (man > 21) return false;
  const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, At<uint64_t>(kMatchMain), man);
  if (!CallFromPesFrame<bool>(s, pes_fn_140A6E320, int64_t(At<int8_t>(record + kMotion)))) return false;
  const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  const uint32_t until = uint32_t(At<uint16_t>(record + kMotionMark)) + uint32_t(int64_t(fps * kAfter_s + 0.5f));
  return uint32_t(At<uint16_t>(record + kMotionFrame)) < until;
}

void TheirManKicking(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const int side = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x28;
  const bool yes = Kicking(s, match_ai, side);
  s.gpr[RSP] += 0x28;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(14052A700, TheirManKicking, 1)
