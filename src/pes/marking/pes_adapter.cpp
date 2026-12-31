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

void DepthOfTheBackLine(PesState& s) {
  constexpr uint64_t kBelowTheReturnAddress = 0x88;  // three registers and 0x70 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  s.gpr[RSP] -= kBelowTheReturnAddress;
  BackLine(s, marking, side, team);
  s.gpr[RSP] += kBelowTheReturnAddress;
}
// (marking, side, team, order of the opponents, count of the listed)
void ListThoseToMark(PesState& s) {
  constexpr uint64_t kBelowTheReturnAddress = 0x188, kFifthArgument = 0x28;  // seven registers and 0x150 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8], listed = s.gpr[R9];
  uint8_t& count = At<uint8_t>(At<uint64_t>(s.gpr[RSP] + kFifthArgument));
  s.gpr[RSP] -= kBelowTheReturnAddress;
  WhoNeedsAMarker(s, marking, side, team, listed, count);
  s.gpr[RSP] += kBelowTheReturnAddress;
}

// (marking, side, team, their order)
void MayMark(PesState& s) {
  constexpr uint64_t kBelowTheReturnAddress = 0xD8;  // eight registers and 0x98 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  s.gpr[RSP] -= kBelowTheReturnAddress;
  WhoMayMark(s, marking, side, team);
  s.gpr[RSP] += kBelowTheReturnAddress;
}
// (marking, side, team)
void Plan(PesState& s) {
  constexpr uint64_t kBelowTheReturnAddress = 0x48;  // five registers and 0x20 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  s.gpr[RSP] -= kBelowTheReturnAddress;
  MarkByPlan(s, marking, side, team);
  s.gpr[RSP] += kBelowTheReturnAddress;
}
// (marking, side, team, count of the listed)
void SetPiece(PesState& s) {
  constexpr uint64_t kBelowTheReturnAddress = 0x2D8;  // four registers and 0x2B8 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint8_t count = uint8_t(s.gpr[R9]);
  s.gpr[RSP] -= kBelowTheReturnAddress;
  MarkAtSetPiece(s, marking, side, count);
  s.gpr[RSP] += kBelowTheReturnAddress;
}
// (marking, side, team, count of the listed)
void HandBack(PesState& s) {
  constexpr uint64_t kBelowTheReturnAddress = 0x138;  // seven registers and 0x100 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  const uint8_t count = uint8_t(s.gpr[R9]);
  s.gpr[RSP] -= kBelowTheReturnAddress;
  GiveBackOrHandOn(s, marking, side, team, count);
  s.gpr[RSP] += kBelowTheReturnAddress;
}
void Pair(PesState& s) {
  constexpr uint64_t kBelowTheReturnAddress = 0x198;  // seven registers and 0x160 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  const uint8_t count = uint8_t(s.gpr[R9]);
  s.gpr[RSP] -= kBelowTheReturnAddress;
  PairTheRest(s, marking, side, team, count);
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
PES_REPLACE(140531260, DepthOfTheBackLine, {s.gpr[RCX], sizeof(Marking)})
PES_REPLACE(140531490, MayMark, {s.gpr[RCX], sizeof(Marking)})
PES_REPLACE(14052F4F0, Plan, {s.gpr[RCX], sizeof(Marking)})
PES_REPLACE(140530320, SetPiece, {s.gpr[RCX], sizeof(Marking)})
PES_REPLACE(14052F720, HandBack, {s.gpr[RCX], sizeof(Marking)})
PES_REPLACE(140532F70, Pair, {s.gpr[RCX], sizeof(Marking)})
PES_REPLACE(1405325E0, ListThoseToMark, {s.gpr[RCX], sizeof(Marking)}, {pes::At<uint64_t>(s.gpr[RSP] + 0x28), 1})
