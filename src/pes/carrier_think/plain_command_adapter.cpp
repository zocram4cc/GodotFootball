// PES's 0x14210F090: (the command, unused, the carrier's thought) -> the command for him when nothing else is asked: at the restart of kind 6 an
// empty command 0x68, else command 0x19 towards the point 0x142119D40 finds.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"

#define PES_FUNCTIONS(X) X(142119D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;

enum { RCX = 1, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kPlayingRules = 0x116C, kRestart = 0x1554;
constexpr uint64_t kCommandKind = 0x04, kCommandMan = 0x08, kCommandPoint = 0x0C;
constexpr int kStopped = 3, kRestartSix = 6;  // of the rules (OPEN)
constexpr int kDoNothing = 0x68, kGoOn = 0x19;

void PlainCommand(PesState& s) {
  const uint64_t command = s.gpr[RCX], thought = s.gpr[R8];
  const uint64_t rules = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainRules);
  At<uint64_t>(command + 8) = 0;
  At<uint64_t>(command + 0x10) = 0;
  if (At<int32_t>(rules + kPlayingRules) == kStopped && At<int32_t>(rules + kRestart) == kRestartSix) {
    At<uint64_t>(command + kCommandKind) = kDoNothing;
    At<uint64_t>(command + kCommandPoint) = 0;
    At<uint32_t>(command + 0x14) = 0;
  } else {
    At<int32_t>(command + kCommandKind) = kGoOn;
    At<uint32_t>(command + kCommandMan) = At<uint32_t>(thought);
  }
  s.gpr[RSP] -= 0x38;
  const uint64_t point = CallFromPesFrame<uint64_t>(s, pes_fn_142119D40, thought, s.gpr[RSP] + 0x20);
  s.gpr[RSP] += 0x38;
  if (command + kCommandPoint != point) At<Vec3>(command + kCommandPoint) = At<Vec3>(point);
}

}  // namespace

PES_REPLACE(14210F090, PlainCommand, {s.gpr[1] + 4, 0x14})
