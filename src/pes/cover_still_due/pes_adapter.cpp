// Between PES's match and due.hpp: 0x14062FF60 (the asker's object, the record, what is asked) answers a byte.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "due.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::cover_still_due;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kAskerSide = 0x10, kRecordMan = 0x00, kRecordX = 0x04, kRecordKind = 0x10, kRecordFlag = 0x36;
constexpr uint64_t kDirection = 0x254, kMansCount = 0x87D4, kSidesCount = 0x877C, kSpot = 0x2482C, kSideLines = 0x3C;

struct Record {
  uint64_t asker, record, side_object;
  float FieldDeep() const { return At<float>(At<uint64_t>(Main() + kMainField) + 0x18); }
  float Direction() const { return float(At<int8_t>(side_object + kDirection)); }
  float X() const { return At<float>(record + kRecordX); }
  int Kind() const { return At<int32_t>(record + kRecordKind); }
  int MansCount() const { return At<uint8_t>(side_object + kMansCount + int64_t(At<int32_t>(record + kRecordMan)) * 8); }
  int SidesCount() const { return At<uint8_t>(side_object + kSidesCount); }
  uint64_t Analysis() const { return At<uint64_t>(At<uint64_t>(asker) + 0x18); }
  float Spot() const { return Direction() * At<float>(Analysis() + kSpot); }
  float Line() const { return Direction() * At<float>(Analysis() + kSideLines + int64_t(At<int32_t>(asker + kAskerSide)) * 20); }
  bool Flag() const { return At<uint8_t>(record + kRecordFlag) != 0; }
};

void CoverStillDueReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], asker = s.gpr[RCX], record = s.gpr[RDX];
  const int ask = int32_t(uint32_t(s.gpr[R8]));
  s.gpr[RSP] = entry - kFrame;
  const uint64_t side = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(asker + kAskerSide));
  s.gpr[RSP] = entry;
  s.gpr[RAX] = IsDue(Record{asker, record, side}, ask);
}

}  // namespace

PES_REPLACE_ANSWERS(14062FF60, CoverStillDueReplaced, 1)
