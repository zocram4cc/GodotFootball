// Between PES's match and marking.hpp: 0x140534A20 (called every frame for a computer team) and 0x1405346E0 inside it.
#include "../pes_replace.hpp"
#include "marking.hpp"

namespace {

using namespace pes::marking;
using pes::At;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// Both take their arguments before anything of PES's is asked: a call changes the registers. HandOver's calls run where PES's would.
void Orders(PesState& s) {
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  Mark(s, marking, side, team, uint8_t(s.gpr[R9]) != 0);
}
void PassesAndHandOver(PesState& s) {
  constexpr uint64_t kBelowTheReturnAddress = 0xD8;  // PES's frame: seven registers and 0xA0 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8], listed = s.gpr[R9];
  s.gpr[RSP] -= kBelowTheReturnAddress;
  HandOver(s, marking, side, team, listed);
  s.gpr[RSP] += kBelowTheReturnAddress;
}

constexpr uint64_t kOrdersBytes = 4 * pes::defence::kTeamSize, kHistoriesBytes = pes::defence::kOrderHistoryBytes * pes::defence::kTeamSize,
                   kPlacesBytes = pes::defence::kOrderPlaceBytes * pes::defence::kTeamSize;

}  // namespace

#define THE_MARKING                                                                                                                             \
  {s.gpr[RCX], sizeof(Marking)}, {s.gpr[R8] + pes::defence::kTeamOrders, kOrdersBytes}, {s.gpr[R8] + pes::defence::kTeamOrderHistory, kHistoriesBytes}, \
      {s.gpr[R8] + pes::defence::kTeamOrderPlaces, kPlacesBytes}, {s.gpr[R8] + pes::defence::kTeamMarks, kOrdersBytes}

PES_REPLACE(140534A20, Orders, THE_MARKING)
PES_REPLACE(1405346E0, PassesAndHandOver, THE_MARKING)
