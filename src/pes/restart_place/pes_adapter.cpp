// (the asker, the match, the set piece's record, the pad's record).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "which_place.hpp"

#define PES_FUNCTIONS(X) X(140927AB0) X(140929610) X(140A3C9B0) X(1409232C0) X(14092E7E0) X(14092F5B0) X(14092F320) X(140926C90)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x48;  // PES's own room below its caller
constexpr uint64_t kMan = 0x18, kPlace = 0x624, kTeams = 0x7E0, kOwnPlace = 0xACA0, kWay = 0xACAC, kFlag = 0xC76D;  // of the asker
constexpr uint64_t kMatchState = 0x116C, kMatchKindByte = 0x11B0, kMatchStep = 0x1554, kMatchSide = 0x1558;
constexpr uint64_t kDuties = 0xA2A0, kPlaces = 0x26C, kPlaceBytes = 0x40;  // of the set piece's record, by a man's number

struct Says {
  PesState& s;
  const uint64_t match, set_piece;
  const int32_t man, number;

  int State() { return At<int32_t>(match + kMatchState); }
  int Step() { return At<int32_t>(match + kMatchStep); }
  int MatchKind() { return At<uint8_t>(match + kMatchKindByte); }
  int Duty() { return At<int32_t>(set_piece + kDuties + uint64_t(number) * 4); }
  bool Excused() { return CallFromPesFrame<bool>(s, pes_fn_140A3C9B0, match, man); }
};

void Send(PesState& s) {
  const uint64_t asker = s.gpr[RCX], match = s.gpr[RDX], set_piece = s.gpr[R8], pad = s.gpr[R9], entry = s.gpr[RSP];
  if (match == 0 || set_piece == 0) return;
  const int32_t man = At<int32_t>(asker + kMan);
  if (At<int32_t>(match + kMatchSide) == int32_t(man >= 11 && man < 22)) return;
  s.gpr[RSP] = entry - kFrame;
  const float pace = CallFromPesFrame<float>(s, pes_fn_140927AB0, At<uint64_t>(asker + kTeams), set_piece, match, uint32_t(man));
  Says says{s, match, set_piece, man, uint32_t(man) <= 21 ? man % 11 : 0};
  const pes::restart_place::Place which = pes::restart_place::Which(says);
  if (which == pes::restart_place::Place::kOwnNow) {
    At<Vec3>(asker + kPlace) = At<Vec3>(asker + kOwnPlace);
  } else if (which != pes::restart_place::Place::kNone) {
    const uint64_t to = which == pes::restart_place::Place::kOwn ? asker + kOwnPlace : set_piece + kPlaces + uint64_t(says.number) * kPlaceBytes;
    CallFromPesFrame<void>(s, pes_fn_140929610, asker + kPlace, asker + kWay, to, pace, At<uint64_t>(asker + kTeams),
                           At<int32_t>(asker + kMan));
  }
  CallFromPesFrame<void>(s, pes_fn_1409232C0, asker, asker + kPlace, -1.0f);
  CallFromPesFrame<void>(s, pes_fn_14092E7E0, asker, uint8_t{1});
  CallFromPesFrame<void>(s, pes_fn_14092F5B0, asker, pad, uint8_t(At<uint8_t>(asker + kFlag) == 0));
  CallFromPesFrame<void>(s, pes_fn_14092F320, asker, pad);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(140926C90, Send, {s.gpr[RCX], 0xD000})
