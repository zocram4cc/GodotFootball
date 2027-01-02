// 0x1409F2450(he, asked) -> the motion: the asked one, or what his own motion and the ball's last event make of it. No arithmetic: the rule is the
// order of PES's questions, so it stands here with the reading.
#include "../defence_match.hpp"
#include "../keeper_memory.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(140A48910) X(140A6E090) X(140A6E3F0) X(140A6E300) X(140A6E150) X(140A627E0) X(140A6E5E0) X(140A6E1C0) X(140A48A10) X(140A62FE0) X(140A3E7D0) \
  X(140A60300) X(140A3E190) X(140A6E470) X(140A60530)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::keeper;
using namespace pes::next_motion;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kAskedMotion = 0x04, kAskedKind = 0x58, kEventsAt = 0xE0, kPlayPhase = 0x116C, kBodyAction = 0x5D0;

int Choose(PesState& s, uint64_t self, uint64_t asked) {
  const Numbers& n = kPes;
  const Thinks& he = At<Thinks>(self);
  const uint64_t base = s.gpr[RSP];  // PES's stack at its calls
  const uint64_t name_at = base + 0x50, event_at = base + 0x58;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint64_t motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), he.player);
  int chosen = At<int32_t>(asked + kAskedMotion);
  const uint64_t events = At<uint64_t>(he.teams + kEventsAt);
  const auto his = [&] { return int(At<int8_t>(motion + 1)); };
  const auto is = [&](void (*question)(PesState&), int of) { return CallFromPesFrame<bool>(s, question, of); };

  if (chosen != n.none) {
    if (At<int32_t>(match + kPlayPhase) != 1) return chosen;
    if (is(pes_fn_140A6E090, chosen)) return chosen;
    if (!is(pes_fn_140A6E3F0, chosen)) return chosen;
    if (is(pes_fn_140A6E300, chosen)) return chosen;
    if (is(pes_fn_140A6E150, his())) {
      const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, he.teams, 0);
      if (carrier <= 21 && he.player == carrier && !is(pes_fn_140A6E150, chosen) && !is(pes_fn_140A6E5E0, chosen) && !is(pes_fn_140A6E1C0, chosen))
        chosen = At<uint8_t>(motion + 1) == n.kept ? n.kept : n.other;
    }
    if (At<int32_t>(asked + kAskedKind) != 1) return chosen;
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), he.player);
    if (At<int32_t>(body + kBodyAction) == 1) At<int32_t>(asked + kAskedMotion) = n.turning;
    return chosen;
  }

  At<uint64_t>(name_at) = CallFromPesFrame<uint64_t>(s, pes_fn_140A62FE0, he.teams, he.player);
  const uint64_t last = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E7D0, events, event_at, 0);
  if (CallFromPesFrame<bool>(s, pes_fn_140A60300, last, name_at)) {
    const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(he.teams + kEventsAt), 0);
    if (At<int32_t>(event) != 8) return is(pes_fn_140A6E150, his()) ? his() : n.other;
  }
  if (is(pes_fn_140A6E470, his()) && At<int32_t>(match + kPlayPhase) == 1) return n.plain;
  if (is(pes_fn_140A6E150, his())) {
    const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E7D0, events, name_at, 0);
    if (CallFromPesFrame<bool>(s, pes_fn_140A60530, again)) return n.plain;
  }
  return is(pes_fn_140A6E3F0, his()) ? his() : n.plain;
}

void ChoosesTheMotion(PesState& s) {
  const uint64_t self = s.gpr[RCX], asked = s.gpr[RDX];
  s.gpr[RSP] -= 0x48;
  const int chosen = Choose(s, self, asked);
  s.gpr[RSP] += 0x48;
  s.gpr[RAX] = uint32_t(chosen);
}

}  // namespace

PES_REPLACE_ANSWERS(1409F2450, ChoosesTheMotion, 4, {s.gpr[RDX], 0x60})
