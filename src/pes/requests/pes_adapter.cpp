// Five short ones of PES's that hand a request on. The object keeps, at +0xC40, what picks the handler for a kind of request (0x1406D9010).
//   0x1406B4470 (obj, a, b, point): request 52 with the point.        0x1406B44F0 (obj, a, b, point, number*): request 26 with both.
//   0x1406B4580 (obj, kind, a, b) and 0x1406B4C10 (obj, kind): straight to the handler's slots +0x68 and +0x10.
//   0x1406BA6C0 (to, what, extra): asks `what` three things and passes them to 0x1406BA5E0.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../translated/pes_dispatch.hpp"
#include "../vectors.hpp"

#define PES_FUNCTIONS(X) X(1406D9010) X(1406BA5E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kHandlers = 0xC40;
constexpr uint64_t kSlotSend = 0x60, kSlotSendBare = 0x68, kSlotDrop = 0x10;  // of a handler's table
constexpr uint64_t kSlotIdOf = 0x18, kSlotFlagOf = 0x30, kSlotValueOf = 0x38;  // of the thing asked about
constexpr uint32_t kWithPoint = 52, kWithPointAndNumber = 26;

// The function in a slot of an object's table.
auto Slot(uint64_t object, uint64_t at) { return pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + at)).fn; }

uint64_t Handler(PesState& s, uint64_t object, uint64_t kind) {
  return CallFromPesFrame<uint64_t>(s, pes_fn_1406D9010, object + kHandlers, kind);
}

void SendWithPoint(PesState& s, uint32_t kind, uint64_t number_at) {
  const uint64_t object = s.gpr[RCX], point = s.gpr[R9];
  const uint64_t a = s.gpr[RDX], b = s.gpr[R8];  // PES hands all 64 bits on: at times they are addresses
  s.gpr[RSP] -= 0x58;
  const uint64_t request = s.gpr[RSP] + 0x30;
  At<Vec3>(request) = At<Vec3>(point);
  At<uint32_t>(request + 0x0C) = number_at ? At<uint32_t>(number_at) : 0;
  At<uint16_t>(request + 0x10) = 0;
  const uint64_t handler = Handler(s, object, kind);
  CallFromPesFrame(s, Slot(handler, kSlotSend), handler, object, a, b, request);
  s.gpr[RSP] += 0x58;
}

void SendPoint(PesState& s) { SendWithPoint(s, kWithPoint, 0); }
void SendPointAndNumber(PesState& s) { SendWithPoint(s, kWithPointAndNumber, At<uint64_t>(s.gpr[RSP] + 0x28)); }

void SendBare(PesState& s) {
  const uint64_t object = s.gpr[RCX], a = s.gpr[R8], b = s.gpr[R9];
  s.gpr[RSP] -= 0x38;
  const uint64_t handler = Handler(s, object, s.gpr[RDX]);
  s.gpr[RSP] += 0x38 + 8;  // PES ends by jumping to the slot, in the caller's place
  CallFromPesFrame(s, Slot(handler, kSlotSendBare), handler, object, a, b);
  s.gpr[RSP] -= 8;
}

void Drop(PesState& s) {
  const uint64_t object = s.gpr[RCX];
  s.gpr[RSP] -= 0x28;
  const uint64_t handler = Handler(s, object, s.gpr[RDX]);
  s.gpr[RSP] += 0x28 + 8;
  CallFromPesFrame(s, Slot(handler, kSlotDrop), handler, object);
  s.gpr[RSP] -= 8;
}

void PassOn(PesState& s) {
  const uint64_t to = s.gpr[RCX], what = s.gpr[RDX], extra = s.gpr[R8];
  s.gpr[RSP] -= 0x38;
  const uint64_t id = CallFromPesFrame<uint64_t>(s, Slot(what, kSlotIdOf), what);
  const uint8_t flag = CallFromPesFrame<uint8_t>(s, Slot(what, kSlotFlagOf), what);
  const uint64_t value = CallFromPesFrame<uint64_t>(s, Slot(what, kSlotValueOf), what);
  CallFromPesFrame(s, pes_fn_1406BA5E0, to, At<uint16_t>(id), value, flag, extra);
  s.gpr[RSP] += 0x38;
}

}  // namespace

PES_REPLACE_ORDERS(1406B4470, SendPoint)
PES_REPLACE_ORDERS(1406B44F0, SendPointAndNumber)
PES_REPLACE_ORDERS(1406B4580, SendBare)
PES_REPLACE_ORDERS(1406B4C10, Drop)
PES_REPLACE_ORDERS(1406BA6C0, PassOn)
