// Between PES's match and list.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "list.hpp"

#define PES_FUNCTIONS(X) X(14063C5C0) X(140227920) X(140227930) X(14063BFD0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::record_list::Record;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kPassFrame = 0x38, kOwnFrame = 0x68, kMoveFrame = 0x38;
constexpr uint64_t kFunctionSecond = 0x20;  // the function object: what it owns at +0, its second word at +0x20
constexpr uint64_t kCopyAt = 0x38, kCopyBytes = 0x28;
constexpr uint64_t kTooMany = 768614336404564650, kBadAlloc = 0x14252FA50, kNoThrow = 0x143706709;

void CopyBackward(PesState& s) {
  s.gpr[RAX] = reinterpret_cast<uint64_t>(pes::record_list::CopyBackward(reinterpret_cast<const Record*>(s.gpr[RCX]),
                                                                          reinterpret_cast<const Record*>(s.gpr[RDX]),
                                                                          reinterpret_cast<Record*>(s.gpr[R8])));
}
void CopyForward(PesState& s) {
  s.gpr[RAX] = reinterpret_cast<uint64_t>(pes::record_list::CopyForward(reinterpret_cast<const Record*>(s.gpr[RCX]),
                                                                         reinterpret_cast<const Record*>(s.gpr[RDX]),
                                                                         reinterpret_cast<Record*>(s.gpr[R8])));
}
void Release(PesState& s, uint64_t function) {
  const uint64_t owned = At<uint64_t>(function);
  if (owned != 0) CallFromPesFrame(s, pes_fn_140227930, owned);
}
// (out, first, last, function) -> out: the function over each record, then handed back emptied and freed.
void ForEach(PesState& s) {
  const uint64_t out = s.gpr[RCX], last = s.gpr[R8], function = s.gpr[R9];
  uint64_t record = s.gpr[RDX];
  s.gpr[RSP] -= kPassFrame;
  for (; record != last; record += sizeof(Record)) CallFromPesFrame(s, pes_fn_14063C5C0, function, record);
  const uint64_t second = At<uint64_t>(function + kFunctionSecond);
  for (int i = 0; i < 4; ++i) s.wr(out + i * 8, 0, 8);
  s.wr(out + kFunctionSecond, second, 8);
  Release(s, function);
  s.gpr[RSP] += kPassFrame;
  s.gpr[RAX] = out;
}
// (out, first, last, function) -> out: the same with a copy of the function in this frame.
void ForEachOfACopy(PesState& s) {
  const uint64_t out = s.gpr[RCX], first = s.gpr[RDX], last = s.gpr[R8], function = s.gpr[R9];
  s.gpr[RSP] -= kOwnFrame;
  const uint64_t copy = s.gpr[RSP] + kCopyAt;
  const uint64_t second = At<uint64_t>(function + kFunctionSecond);
  for (uint64_t at = 0; at < kCopyBytes - 8; at += 8) s.wr(copy + at, 0, 8);
  s.wr(copy + kFunctionSecond, second, 8);
  CallFromPesFrame(s, pes_fn_14063BFD0, out, first, last, copy);
  Release(s, function);
  s.gpr[RSP] += kOwnFrame;
  s.gpr[RAX] = out;
}
// (out, wanted) -> out: {where, how many}: as many of the wanted as there is room for, halving while there is none.
void RoomFor(PesState& s) {
  const uint64_t out = s.gpr[RCX];
  int64_t wanted = int64_t(s.gpr[RDX]);
  uint64_t room = 0;
  s.gpr[RSP] -= kMoveFrame;
  if (wanted < 0) {
    wanted = 0;
  } else {
    if (uint64_t(wanted) > kTooMany) {  // PES throws here
      const uint64_t target = At<uint64_t>(kBadAlloc);
      const PesDispatch thrown = pes_dispatch_lookup(target);
      if (thrown.fn == 0) pes_dispatch_missing(target);
      CallFromPesFrame(s, thrown.fn);
    }
    for (; wanted > 0; wanted /= 2) {
      room = CallFromPesFrame<uint64_t>(s, pes_fn_140227920, uint64_t(wanted) * sizeof(Record), kNoThrow);
      if (room != 0) break;
    }
  }
  s.gpr[RSP] += kMoveFrame;
  s.wr(out, room, 8);
  s.wr(out + 8, uint64_t(wanted), 8);
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14063BF40, CopyBackward, 8, {s.gpr[R8] - (s.gpr[RDX] - s.gpr[RCX]), s.gpr[RDX] - s.gpr[RCX]})
PES_REPLACE_ANSWERS(14063C060, CopyForward, 8, {s.gpr[R8], s.gpr[RDX] - s.gpr[RCX]})
PES_REPLACE_ANSWERS(14063BFD0, ForEach, 8, {s.gpr[RCX], kCopyBytes})
PES_REPLACE_ANSWERS(14063C0F0, ForEachOfACopy, 8, {s.gpr[RCX], kCopyBytes})
PES_REPLACE_ANSWERS(14063C410, RoomFor, 8, {s.gpr[RCX], 16})
