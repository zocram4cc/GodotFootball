// Do two men share a word of their team by the touch line (0x140630D50)? See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38;

// (object {side at +0x10}, place {other man, +0xC across, +0x10 a word}, man, which side of the pitch: 0 one, 1 the other, else either)
void OnTheSameWing(PesState& s) {
  using pes::wing_pair::kNumbers;
  constexpr uint64_t kPitch = 0x2AA8, kTeamStates = 0xA2A0, kTeamAttacks = 0x254, kTeamManWord = 0x87D0;  // OPEN the last
  const uint64_t rsp = s.gpr[RSP], self = s.gpr[RCX], place = s.gpr[RDX];
  uint32_t man = uint32_t(s.gpr[R8]);
  const uint32_t mode = uint32_t(s.gpr[R9]);
  const float touch = At<float>(At<uint64_t>(Main() + kPitch) + pes::shape::kPitchTouchLine);
  s.gpr[RSP] = rsp - kFrame;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<int32_t>(self + 0x10));
  s.gpr[RSP] = rsp;
  man = man <= 21 ? man % 11 : 0;
  const float more = man < 11 && At<uint32_t>(team + kTeamStates + 4 * uint64_t(man)) == 50 ? kNumbers.more_in_state_50_m : 0.0f;
  const float across = At<float>(place + 0xC);
  bool so = false;
  if (!(touch - kNumbers.from_touch_line_m - more > std::fabs(across))) {
    const float way = 0.0f > float(At<int8_t>(team + kTeamAttacks)) * across ? -1.0f : 1.0f;  // one for a non-number, as PES's jump
    const bool wing = mode == 0 ? way < 0.0f : mode == 1 ? !(0.0f > way) : true;
    if (wing) {
      const uint32_t word = At<uint32_t>(team + kTeamManWord + 8 * uint64_t(man));
      so = word == At<uint32_t>(place + 0x10) && word == At<uint32_t>(team + kTeamManWord + 8 * int64_t(At<int32_t>(place)));
    }
  }
  s.gpr[RAX] = so;
}

}  // namespace

PES_REPLACE_ANSWERS(140630D50, OnTheSameWing, 1)
