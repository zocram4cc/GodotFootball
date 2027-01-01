// Between PES's match and order.hpp.
#include <cstring>

#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "order.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A30) X(140A72E70) X(14050D250) X(140A81860) X(1405B8A00) X(140A81AC0) X(14050CD70) X(14050EE40) X(14159FA0C)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::kick_order;
using pes::At;
using pes::carrier::AddressOf;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kData = 0x1436F3DC8, kDataRecords = 0x180, kDataMatch = 0x270, kDataField = 0x2AA8, kRecordBytes = 0x74,
                   kRecordPlayer = 0x20, kMatchTick = 0x1198, kTeamForward = 0x254;
constexpr uint32_t kRecords = 24;
constexpr uint64_t kControllerFirst = 0x3B8, kControllerSecond = 0x3C0, kSecondPart = 0x148, kControllerByte = 0x55;
constexpr uint64_t kPartBytes = 44, kParts = 22, kPartsAt = 4, kPartDestructor = 0x141794410;

struct OrderInPes : Questions {
  PesState& s;
  uint64_t controller = 0, asked = 0, field = 0, records = 0, match = 0;
  uint32_t third = 0, man = 0, fifth = 0;
  uint8_t sixth = 0, seventh = 0, forward = 0;
  alignas(16) float aim[4] = {};
  alignas(16) float given[4] = {};
  alignas(16) uint8_t record[0x3F0];

  explicit OrderInPes(PesState& state) : s(state) {}
  uint64_t Data() { return s.rd(kData, 8); }
  uint32_t SlotOf(uint32_t number) {
    if (number <= 21)
      for (uint32_t j = 0; j < kRecords; ++j)
        if (At<uint32_t>(records + kRecordBytes * j + kRecordPlayer) == number) return j;
    return kRecords;
  }
  unsigned Region() override {
    match = At<uint64_t>(Data() + kDataMatch);
    const uint32_t own = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
    const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), own);
    field = At<uint64_t>(Data() + kDataField);
    records = At<uint64_t>(Data() + kDataRecords);
    forward = At<uint8_t>(team + kTeamForward);
    return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A72E70, field, At<float>(asked), At<float>(asked + 8), AddressOf(&forward));
  }
  void AimInRegion(int kind) override {
    const uint64_t to = pes::CallFromPesFrame<uint64_t>(s, pes_fn_14050D250, AddressOf(given), kind, field, asked);
    std::memcpy(aim, &At<uint8_t>(to), 12);
  }
  void AimAsAsked() override { std::memcpy(aim, &At<uint8_t>(asked), 12); }
  void Send(int kind) override {
    pes::CallFromPesFrame(s, pes_fn_140A81860, AddressOf(record));
    pes::CallFromPesFrame(s, pes_fn_1405B8A00, AddressOf(record), At<uint64_t>(At<uint64_t>(controller + kControllerFirst)));
    const uint32_t made = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A81AC0, At<uint64_t>(controller + kControllerSecond) + kSecondPart,
                                                          AddressOf(record));
    const uint32_t frame = pes::CallFromPesFrame<uint16_t>(s, pes_fn_14050CD70);
    const uint32_t tick = At<uint32_t>(match + kMatchTick);
    const uint32_t man_slot = SlotOf(man), third_slot = SlotOf(third);
    pes::CallFromPesFrame(s, pes_fn_14050EE40, controller, third, man, third_slot, man_slot, kind, AddressOf(aim), 2, fifth, sixth, frame,
                          tick, made, 4, seventh, 0, 0u);
  }
};

// (controller, place, third man, man, 5th, 6th, 7th, 8th)
void Send(PesState& s) {
  constexpr uint64_t kBelow = 0x528;  // eight registers and 0x4E8 bytes
  OrderInPes order(s);
  order.controller = s.gpr[RCX];
  order.asked = s.gpr[RDX];
  order.third = uint32_t(s.gpr[R8]);
  order.man = uint32_t(s.gpr[R9]);
  order.fifth = uint32_t(s.rd(s.gpr[RSP] + 0x28, 4));
  order.sixth = uint8_t(s.rd(s.gpr[RSP] + 0x30, 1));
  order.seventh = uint8_t(s.rd(s.gpr[RSP] + 0x38, 1));
  const uint8_t eighth = uint8_t(s.rd(s.gpr[RSP] + 0x40, 1));
  s.gpr[RSP] -= kBelow;
  Order(order, Numbers{});
  At<uint8_t>(order.controller + kControllerByte) = eighth;
  pes::CallFromPesFrame(s, pes_fn_14159FA0C, AddressOf(order.record) + kPartsAt, kPartBytes, kParts, kPartDestructor);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE_ORDERS(1405B8000, Send, {s.gpr[RCX] + kControllerByte, 1})
