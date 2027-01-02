// PES's 0x140630040: (who asks: the match's AI and his side; two arguments handed on; a man) -> yes or no. A man of a line that 0x14062FE40
// singles out is left out when the ball is not ahead of him by -7 (0x140A4C720). Otherwise yes if 0x14062FF60 says so, or he is of the line of
// kind 0 and the ball's place is not of kind 2 (0x140A4F1E0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(14062FE40) X(140A48A10) X(140A4C720) X(14062FF60) X(140A4F1E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kAskSide = 0x10, kAnalysisOfMatchAi = 0x18, kBall = 0x2482C, kDirection = 0x254, kLineKinds = 0x87D0,
                   kBodyPlace = 0x55C;
constexpr float kMargin_m = -7.0f;
constexpr int kKeptLine = 0, kBarredPlace = 2;  // OPEN their names

bool MayJoin(PesState& s, uint64_t asker, uint64_t handed, uint32_t handed_too, uint32_t man) {
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), At<int32_t>(asker + kAskSide));
  const int slot = man <= 21 ? int(man % 11) : 0;
  const uint8_t direction = At<uint8_t>(team + kDirection);
  const uint32_t line = At<uint32_t>(team + kLineKinds + 8 * slot);
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(asker) + kAnalysisOfMatchAi);
  if (CallFromPesFrame<bool>(s, pes_fn_14062FE40, asker, line)) {
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man);
    if (CallFromPesFrame<bool>(s, pes_fn_140A4C720, At<float>(analysis + kBall), At<float>(body + kBodyPlace), direction, kMargin_m)) return false;
  }
  if (CallFromPesFrame<bool>(s, pes_fn_14062FF60, asker, handed, handed_too)) return true;
  const int32_t place = CallFromPesFrame<int32_t>(s, pes_fn_140A4F1E0, analysis + kBall, direction);
  return line == kKeptLine && place != kBarredPlace;
}

void LineMayJoin(PesState& s) {
  const uint64_t asker = s.gpr[RCX], handed = s.gpr[RDX];
  const uint32_t handed_too = uint32_t(s.gpr[R8]), man = uint32_t(s.gpr[R9]);
  s.gpr[RSP] -= 0x38;
  const bool yes = MayJoin(s, asker, handed, handed_too, man);
  s.gpr[RSP] += 0x38;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140630040, LineMayJoin, 1)
