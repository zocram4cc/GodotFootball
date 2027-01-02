// (the coach's record of a side) -> a place of his team sheet, or 255.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "go_off.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A489D0) X(140A3AF60) X(1410A3660) X(140A3AE30) X(140A3F390) X(140520E50) X(140A3AC20) X(140A58550) X(140A3B520) X(140A62B30)  \
  X(141B59E20) X(1408C7580) X(140521E40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::Main;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x148;  // PES's own room below its caller
constexpr uint64_t kBenchSide = 0x08, kBenchKept = 0x20, kBenchTeams = 0x368;

struct Coach {
  PesState& s;
  const uint64_t bench, match;
  const int side;
  const uint64_t team, squad, pads;

  template <class R = bool, class... A>
  R Ask(void (*fn)(PesState&), A... args) { return CallFromPesFrame<R>(s, fn, args...); }

  uint64_t Sheet(uint64_t of, int place) { return Ask<uint64_t>(pes_fn_140A3AF60, of, place); }
  uint64_t Position(int place) { return Ask<uint64_t>(pes_fn_140A3AE30, squad, place); }
  bool IsOn(int place) {
    const uint32_t man = uint32_t(side * 11 + place);
    return man < pes::touch::kPlayers && At<uint8_t>(match + pes::touch::kMatchOnPitch + man) != 0;
  }
  int Role(int place) { return At<int32_t>(team + pes::touch::kTeamPlaceKinds + uint64_t(place) * 4); }
  bool Skips(int place) { return Ask(pes_fn_1410A3660, Sheet(squad, place)); }
  bool MayBeTaken(int place) {
    const uint64_t position = Position(place);
    return Ask(pes_fn_140A3AC20, squad, place, position, pads);
  }
  bool IsKept(int place) {
    const uint64_t position = Position(place);
    return Ask(pes_fn_140A3F390, bench + kBenchKept, position);
  }
  int Worth(int place) { return Ask<uint8_t>(pes_fn_140520E50, bench, place, 13, 0); }
  // A forward's worth goes down with what he has left.
  int TiredWorth(int place) {
    const uint32_t man = uint32_t(At<int32_t>(bench + kBenchSide) * 11 + place);
    if (man > 21) return 0;
    const uint8_t left = Ask<uint8_t>(pes_fn_140A58550, Ask<uint64_t>(pes_fn_140A489F0, Main(), man));
    float share = float(left) / 100.0f;
    const uint64_t now = Ask<uint64_t>(pes_fn_140A489D0, Main(), At<int32_t>(bench + kBenchSide));
    const uint64_t sheet = Sheet(now, place);
    if (!Ask(pes_fn_140A3B520, sheet)) return 0;
    const uint64_t player = Ask<uint64_t>(pes_fn_140A62B30, At<uint64_t>(bench + kBenchTeams), man);
    const uint64_t record = Ask<uint64_t>(pes_fn_141B59E20, sheet);
    const uint16_t value = Ask<uint16_t>(pes_fn_1408C7580, record, player);
    share = share * 0.30000001192092896f + 0.699999988079071f;
    return uint8_t(uint64_t(float(value) * share));
  }
};

void Pick(PesState& s) {
  const uint64_t bench = s.gpr[RCX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  const int side = At<int32_t>(bench + kBenchSide);
  const uint64_t match = pes::touch::Match();
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t squad = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), side);
  Coach coach{s, bench, match, side, team, squad, At<uint64_t>(Main() + pes::touch::kMainPads)};
  const int place = pes::go_off::Pick(coach);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint32_t(place);
}

}  // namespace

PES_REPLACE_ANSWERS(140521E40, Pick, 4)
