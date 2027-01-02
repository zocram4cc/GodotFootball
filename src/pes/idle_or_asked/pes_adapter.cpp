// The record made for what a man was asked (0x14210ECA0), read from and written to PES's memory. See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A489F0) X(140A6E1C0) X(142119D80) X(14210E880)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::idle_or_asked::kNumbers;
using pes::shape::AddressOf;
using pes::shape::Main;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kFrameBytes = 0x68, kRecordAbility = 0x1, kRecordUsed = 0x1C, kRecordAllowed = 0x1A, kPadAbility = 0x14;
constexpr uint64_t kMatchOfMain = 0x270, kMatchState = 0x116C;

void Idle(uint64_t record, uint64_t asked) {
  const int32_t state = At<int32_t>(At<uint64_t>(Main() + kMatchOfMain) + kMatchState);
  At<int32_t>(record + 0x4) = kNumbers.idle_action + (state != kNumbers.idle_match_state);
  At<uint64_t>(record + 0x24) = 0;
  At<uint32_t>(record + 0x2C) = 0;
  At<uint64_t>(record + 0x30) = kNumbers.idle_unknown_30;
  At<uint32_t>(record + 0x38) = 0;
  At<uint8_t>(record + 0x3C) = 0;
  At<uint64_t>(record + 0x40) = kNumbers.idle_unknown_40;
  At<uint16_t>(record + 0x48) = 0;
  At<uint32_t>(record + 0x40) = At<uint32_t>(asked);
  At<uint32_t>(record + 0x44) = At<uint32_t>(asked + 4);
  At<uint8_t>(record + 0x48) = At<uint8_t>(asked + 8);
  At<uint8_t>(record + 0x49) = At<uint8_t>(asked + 9) != 0;
}

void Build(PesState& s, uint64_t record, uint64_t man, uint64_t asked) {
  uint32_t request[4] = {};
  CallFromPesFrame(s, pes_fn_142119D80, AddressOf(request));
  const uint32_t what = At<uint32_t>(asked);
  request[1] = At<uint32_t>(asked + 4);
  request[2] = 0;
  if (what == uint32_t(kNumbers.asked_alone)) request[0] = 1;
  else request[0] = what - uint32_t(kNumbers.asked_first) < uint32_t(kNumbers.asked_count) ? 5 : 4;
  CallFromPesFrame(s, pes_fn_14210E880, record, man, AddressOf(request));
}

// (the record, the man's handle, what was asked) -> the record filled
void IdleOrAsked(PesState& s) {
  const uint64_t record = s.gpr[RCX], man = s.gpr[RDX], asked = s.gpr[R8];
  s.gpr[RSP] -= kFrameBytes;
  const auto player = [&] { return At<uint32_t>(At<uint64_t>(man)); };
  const uint64_t info = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), player());
  const uint64_t pad = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), player());
  const bool able = CallFromPesFrame<bool>(s, pes_fn_140A6E1C0, int32_t(At<int8_t>(info + kRecordAbility)));
  if (able && At<uint16_t>(info + kRecordUsed) >= At<uint16_t>(info + kRecordAllowed))
    Build(s, record, man, asked);
  else if (CallFromPesFrame<bool>(s, pes_fn_140A6E1C0, At<uint32_t>(pad + kPadAbility)))
    Build(s, record, man, asked);
  else
    Idle(record, asked);
  s.gpr[RSP] += kFrameBytes;
}

}  // namespace

PES_REPLACE(14210ECA0, IdleOrAsked, {s.gpr[RCX] + 0x4, 4}, {s.gpr[RCX] + 0x24, 0x26})
