// Between PES's match and rules.hpp: 0x140928FC0 (the man's mind, his command), the run of one man's think: it gathers what the think is told
// (mind + 0xACE8), clears his command's parts, runs the planners in PES's order and finishes. Asked by 0x140925470.
#include <cstdint>
#include <cstring>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(14092E7E0) X(14092F5B0) X(140A0C3E0) X(140A48A30) X(140A48910) X(140927470) X(140A3E7D0) X(140A60530) X(140A65B80) X(140A6E5E0)  \
  X(1409F5530) X(140927D50) X(140A63F80) X(140A676B0) X(140A66FF0) X(140921B20) X(140A85270) X(140A85820) X(141794410)              \
  X(1409257B0) X(14092ED30) X(1409F20C0) X(140A3F560) X(140A6BF50) X(140A6BCA0) X(14092F6D0) X(140924300) X(1408BFCB0)              \
  X(1408BFA40) X(14092F320)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::man_thinks;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMain = 0x1436F3DC8;
// of the mind
constexpr uint64_t kMan = 0x18, kFirst = 0x7D8, kTeams = 0x7E0, kMemory = 0x950, kOwn = 0x4BD8, kTold = 0xACE8, kPlans = 0xAD38, kTiming = 0xC76C;
constexpr uint64_t kWorkBytes = 0x874, kRoom = 0x40, kWork = 0x50;  // and where PES keeps them in its frame

uint64_t Main() { return At<uint64_t>(kMain); }

void Gather(PesState& s, uint64_t mind, uint64_t command) {
  const Numbers& n = kNumbers;
  CallFromPesFrame(s, pes_fn_14092E7E0, mind, 0);
  CallFromPesFrame(s, pes_fn_14092F5B0, mind, command, 0);
  CallFromPesFrame(s, pes_fn_140A0C3E0, mind + kMemory, At<uint64_t>(At<uint64_t>(mind + kTeams) + 0xE0));
  const int32_t first = At<int32_t>(mind + kMan);
  const int side = first >= 11 && first < 22 ? 1 : 0;
  const int slot = uint32_t(first) <= 21 ? int(uint32_t(first) % 11) : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t clock = At<uint64_t>(Main() + 0x270);
  const uint64_t events = At<uint64_t>(At<uint64_t>(mind + kTeams) + 0xE0);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), At<int32_t>(mind + kMan));
  const uint64_t state = At<uint64_t>(Main() + 0x1A8);
  const uint64_t teams = At<uint64_t>(mind + kTeams);
  const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140927470, teams, At<uint64_t>(teams + 0x68), At<int32_t>(mind + kMan));

  const uint64_t told = mind + kTold;
  At<uint32_t>(told) = At<uint32_t>(clock + 0x1198);
  At<int32_t>(told + 4) = At<int32_t>(mind + kMan);
  At<uint64_t>(told + 0x20) = state;
  At<uint64_t>(told + 0x28) = record;
  At<uint64_t>(told + 0x30) = mind + kOwn;
  At<uint64_t>(told + 0x40) = 0;
  At<uint64_t>(told + 0x38) = 0;
  At<uint16_t>(told + 0x14) = 0;
  At<uint8_t>(told + 0x48) = 0;
  At<uint8_t>(told + 0x16) = 0;
  At<uint32_t>(told + 0x18) = 0;

  const uint64_t room = s.gpr[RSP] + kRoom;
  const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E7D0, events, room, 0);
  if (CallFromPesFrame<bool>(s, pes_fn_140A60530, event)) {
    At<uint8_t>(mind + kTiming) = 0;
  } else if (record != 0 && At<uint8_t>(record) < 248 && (At<uint8_t>(record) & 127) == n.record_code &&
             At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A65B80, record, room) + 8) == n.nobody &&
             CallFromPesFrame<bool>(s, pes_fn_140A6E5E0, int(At<int8_t>(body + 1)))) {
    At<uint8_t>(mind + kTiming) = Timing(At<uint8_t>(mind + kTiming), At<uint16_t>(body + 0x1A), At<uint16_t>(body + 0x1C));
  }

  At<uint64_t>(mind + 0xAD20) = At<uint64_t>(mind + kTeams);
  At<uint64_t>(mind + 0xAD28) = At<uint64_t>(mind + kFirst);
  At<uint8_t>(mind + 0xACFE) = At<uint8_t>(mind + kTiming);
  const uint64_t place = CallFromPesFrame<uint64_t>(s, pes_fn_1409F5530, room, mind + kMan, mind + 0xACB8,
                                        At<uint64_t>(mind + kTeams));
  if (mind + 0xACF0 != place) At<Vec3>(mind + 0xACF0) = At<Vec3>(place);
  At<uint8_t>(mind + 0xACFC) = 0;
  CallFromPesFrame(s, pes_fn_140927D50, mind + kMan, At<uint64_t>(mind + kTeams), mind + 0xAD31);

  const int32_t flags = At<int32_t>(team + 0x4C00 + 4 * slot);
  if (flags == 0) {
    At<uint16_t>(command + 0x1390) = 0;
    At<uint8_t>(command + 0x1392) = 0;
    At<uint8_t>(command + 0x1398) = 0;
    At<uint8_t>(command + 0x139B) = 0;
    At<uint8_t>(command + 0x13A1) = 0;
    if (!CallFromPesFrame<bool>(s, pes_fn_140A63F80, At<uint64_t>(mind + kTeams), At<int32_t>(mind + kMan), 0)) {
      const int32_t phase = At<int32_t>(clock + 0x116C);
      if (phase == n.open_play || At<int32_t>(clock + 0x173C) != At<int32_t>(mind + kMan) || phase == n.set_phase) At<uint8_t>(mind + 0xAD30) = 1;
    }
  }
  At<float>(mind + 0xAD00) = -1.f;

  // The 0xB4 bytes of his record, into his command.
  const uint64_t places = At<uint64_t>(Main() + 0x180);
  const uint64_t records = At<uint64_t>(At<uint64_t>(mind + kTeams) + 0x68);
  const int32_t man = At<int32_t>(mind + kMan);
  int at = n.places;
  if (uint32_t(man) <= 21)
    for (at = 0; at < n.places && At<int32_t>(places + 116 * at + 0x20) != man; ++at) {
    }
  if (records != 0 && at < n.places) {
    const uint64_t copy = command + 0x1508;
    CallFromPesFrame(s, pes_fn_140A676B0, copy, 11);
    const uint64_t from = CallFromPesFrame<uint64_t>(s, pes_fn_140A66FF0, records, at);
    std::memmove(&At<uint8_t>(copy), &At<uint8_t>(from), 0xB4);
  }
}

void Think(PesState& s, uint64_t mind, uint64_t command) {
  const Numbers& n = kNumbers;
  Gather(s, mind, command);

  CallFromPesFrame(s, pes_fn_140921B20, mind + kPlans);
  // In PES's own frame: the bytes nothing here sets are copied along, as PES copies them.
  const uint64_t work = s.gpr[RSP] + kWork;
  CallFromPesFrame(s, pes_fn_140A85270, work);
  At<uint64_t>(work + 0x86C) = 0;
  At<uint32_t>(work + 0x868) = 0;
  CallFromPesFrame(s, pes_fn_140A85820, work);
  std::memcpy(&At<uint8_t>(mind + 0xB5AC), &At<uint8_t>(work), kWorkBytes);
  At<uint64_t>(mind + 0xC6F8) = mind + 0xA368;
  At<uint64_t>(mind + 0xC700) = mind + 0xAC08;
  At<uint64_t>(mind + 0xC708) = mind + 0xAC50;
  At<uint64_t>(mind + 0xC710) = mind + 0x19E90;
  CallFromPesFrame(s, pes_fn_141794410, work);

  CallFromPesFrame(s, pes_fn_1409257B0, mind, mind + kTold, mind + kPlans, command);
  CallFromPesFrame(s, pes_fn_14092ED30, mind, command);
  if (At<uint64_t>(At<uint64_t>(mind + kFirst) + 0xA08) != 0) CallFromPesFrame(s, pes_fn_1409F20C0, mind, mind + kTold, mind + kPlans);

  const uint64_t clock = At<uint64_t>(Main() + 0x270), pace = At<uint64_t>(Main() + 0x2C0);
  if (pace != 0 && clock != 0 && CallFromPesFrame<bool>(s, pes_fn_140A3F560, pace) && CallFromPesFrame<bool>(s, pes_fn_140A6BF50, clock, 0)) {
    const float passed = CallFromPesFrame<float>(s, pes_fn_140A6BCA0, pace);
    At<float>(mind + 0x1A480) = passed + At<float>(mind + 0x1A480);
  }
  CallFromPesFrame(s, pes_fn_14092F6D0, mind);
  CallFromPesFrame(s, pes_fn_140924300, mind);
  CallFromPesFrame(s, pes_fn_1408BFCB0, mind, mind + 0x1A474);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), At<int32_t>(mind + kMan));
  if (At<uint64_t>(mind + kFirst) != 0 && body != 0 && n.low_m > At<float>(body + 0xC8)) CallFromPesFrame(s, pes_fn_1408BFA40, mind, uint8_t(1));
  CallFromPesFrame(s, pes_fn_14092F320, mind, command);
}

void OneMansThink(PesState& s) {
  constexpr uint64_t kBelow = 0x918;  // seven registers and 0x8E0 bytes
  const uint64_t mind = s.gpr[RCX], command = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  At<uint64_t>(s.gpr[RSP] + 0x38) = uint64_t(-2);  // PES writes it in its frame; something below reads it
  Think(s, mind, command);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(140928FC0, OneMansThink, {s.gpr[RCX] + kTold, 0x50})
