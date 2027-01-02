// Between PES's match and wide.hpp: may a man take a wide place in his own half (0x140630780).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "wide.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(1406405C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kRecordSide = 0x10, kListSlots = 0x14, kTeamDirection = 0x254, kTeamHeld = 0x87D0, kTeamRecords = 0xC48;
constexpr uint64_t kPlaceUp = 0x04, kPlaceAcross = 0x0C, kFieldBoxHalfWidth = 0x1C;

class Man {
 public:
  Man(PesState& s, uint64_t record, uint64_t place, int64_t slot, uint32_t man, uint64_t list)
      : s_(s), record_(record), place_(place), slot_(slot), man_(man), list_(list), nth_(man <= uint32_t(kPlayers - 1) ? man % kTeamSize : 0),
        team_(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<int32_t>(record + kRecordSide))) {}
  float Sign() const { return float(At<int8_t>(team_ + kTeamDirection)); }
  float PlaceUp() const { return At<float>(place_ + kPlaceUp); }
  float PlaceAcross() const { return At<float>(place_ + kPlaceAcross); }
  float BoxHalfWidth() const { return At<float>(At<uint64_t>(Main() + kMainField) + kFieldBoxHalfWidth); }
  bool IsTheSlotsListedMan() const { return At<int32_t>(list_ + kListSlots + slot_ * 4) == int32_t(nth_); }
  bool TeamHoldsSomethingForHim() const { return At<int32_t>(team_ + kTeamHeld + uint64_t(nth_) * 8) != 0; }
  bool PassesPesTest() { return CallFromPesFrame<bool>(s_, pes_fn_1406405C0, At<uint64_t>(record_), team_ + kTeamRecords, man_, 1); }

 private:
  PesState& s_;
  const uint64_t record_, place_;
  const int64_t slot_;
  const uint32_t man_;
  const uint64_t list_, nth_, team_;
};

// (the record, the place, the slot, the man, the list) -> whether
void Test(PesState& s) {
  const uint64_t entry = s.gpr[RSP], record = s.gpr[RCX], place = s.gpr[RDX];
  const int64_t slot = int32_t(s.gpr[R8]);
  const uint32_t man = uint32_t(s.gpr[R9]);
  const uint64_t list = At<uint64_t>(entry + 0x28);
  s.gpr[RSP] = entry - kFrame;
  Man he(s, record, place, slot, man, list);
  const bool is = pes::wide_place::IsFor(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = is;
}

}  // namespace

PES_REPLACE_ANSWERS(140630780, Test, 1)
