// (the events, answer, not older than the latest record) -> the answer: 100 bytes of the shot, or as 0x140A6CD70 leaves it.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "search.hpp"

#define PES_FUNCTIONS(X) X(140A6CD70) X(141794410) X(140A3E3B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x380, kLatestAt = 0x20, kRecordBytes = 800, kAnswerBytes = 100;
constexpr uint64_t kLatestCount = 0x9628, kLatestNewest = 0x962C, kLatestRing = 0x7D28;
constexpr uint64_t kCount = 0x1900, kNewest = 0x1904, kFirst = 0x180698;
constexpr uint64_t kNoRecord = 0x1436F3A40, kNoEvent = 0x1436F3D60;
constexpr uint32_t kRing = 8;
constexpr int kOtherShape = 55;  // a record of this kind holds no event

uint64_t InRing(uint64_t ring, int32_t n) { return ring + uint64_t(int64_t(n < 0 ? n + int32_t(kRing) : n)) * kRecordBytes; }

struct Events {
  const uint64_t events;

  uint64_t Record(int n) {
    if (n == 0) return events + kFirst;
    const uint64_t record = At<uint32_t>(events + kCount) > uint32_t(n) ? InRing(events, At<int32_t>(events + kNewest) - n) : kNoRecord;
    return At<int32_t>(record) == kOtherShape ? kNoEvent : record + 20;
  }
  int KindOf(uint64_t at) { return At<int32_t>(at); }
  uint32_t TickOf(uint64_t at) { return At<uint32_t>(at + 0x10); }
};

void LastShot(PesState& s) {
  const uint64_t events = s.gpr[RCX], answer = s.gpr[RDX], entry = s.gpr[RSP];
  const bool not_older = uint8_t(s.gpr[R8]) != 0;
  s.gpr[RSP] = entry - kFrame;
  const uint64_t latest = s.gpr[RSP] + kLatestAt;
  CallFromPesFrame<void>(s, pes_fn_140A6CD70, answer);
  const uint64_t newest =
      At<uint32_t>(events + kLatestCount) > 0 ? InRing(events + kLatestRing, At<int32_t>(events + kLatestNewest)) : kNoRecord;
  std::memcpy(&At<uint8_t>(latest), &At<uint8_t>(newest), kRecordBytes);
  Events records{events};
  const uint64_t found = pes::last_shot::Find(records, not_older, At<uint32_t>(latest + 8));
  if (found != 0) std::memcpy(&At<uint8_t>(answer), &At<uint8_t>(found), kAnswerBytes);
  CallFromPesFrame<void>(s, pes_fn_141794410, latest);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140A3E3B0, LastShot, 8, {s.gpr[RDX], 0x64})
