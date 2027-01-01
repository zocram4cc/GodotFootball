// Between PES's match and middle.hpp: 0x14052C2A0(asked, man, opponent).
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "middle.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140A55D40) X(14052C440) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::dangerous_middle;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kAskSide = 0x10, kTeamDirection = 0x254, kTeamFlagByNumber = 0xB8C4;  // the flag OPEN
constexpr uint64_t kMainField = 0x2AA8, kFieldBoxLine = 0x18, kFieldBoxWidth = 0x1C;
constexpr uint64_t kBodyUp = 0x55C, kBodyAcross = 0x564, kBodySpeedUp = 0x574, kBodySpeedAcross = 0x57C;

bool IsThere(PesState& s, uint64_t asked, uint32_t man, uint32_t opponent) {
  const int32_t side = At<int32_t>(asked + kAskSide);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const int8_t direction = At<int8_t>(again + kTeamDirection);
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), opponent);
  if (CallFromPesFrame<bool>(s, pes_fn_140A55D40, At<uint64_t>(Main() + kMainPads), side, kPes.pad_asked)) {
    const uint32_t number = man <= 21 ? man % 11 : 0;
    if (number < 11 && At<uint8_t>(team + number + kTeamFlagByNumber) != 0) return false;
  }
  if (!CallFromPesFrame<bool>(s, pes_fn_14052C440, asked, opponent)) return false;
  const unsigned frames = Frames(CallFromPesFrame<float>(s, pes_fn_141E532D0));
  const float up = After(At<float>(body + kBodyUp), At<float>(body + kBodySpeedUp), frames);
  if (!IsDeep(up, float(direction), At<float>(field + kFieldBoxLine))) return false;
  const unsigned later = Frames(CallFromPesFrame<float>(s, pes_fn_141E532D0));
  const float across = After(At<float>(body + kBodyAcross), At<float>(body + kBodySpeedAcross), later);
  return IsCentral(across, At<float>(field + kFieldBoxWidth));
}

void IsInTheMiddle(PesState& s) {
  const uint64_t asked = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]), opponent = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= 0x48;  // PES's stack at its calls
  const bool answer = IsThere(s, asked, man, opponent);
  s.gpr[RSP] += 0x48;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(14052C2A0, IsInTheMiddle, 1, {s.gpr[RCX], 0x18})
