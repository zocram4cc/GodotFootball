// (the asker, the man, the limit, the match) -> whether.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "rank.hpp"

#define PES_FUNCTIONS(X) X(140A40CA0) X(140A3C1C0) X(140A59CA0) X(140A59B20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
// PES's own room below its caller, for the one that looks at the match and for the plain one, and where the list is handed back in it.
constexpr uint64_t kFrame = 0xE8, kPlainFrame = 0xC8, kListAt = 0x50;
constexpr uint8_t kWholeList = 1;  // the fourth argument of 0x140A40CA0, which it reads
constexpr uint64_t kFirstSideList = 68, kSecondSideList = 33284;  // of the asker
constexpr uint64_t kVariant = 0x14, kVariantByte = 0x18;
// PES's three tables of ranks, by place in the ordering; the second side's follow the first's.
constexpr uint64_t kTableUsual = 0x142644F10, kTableVariant = 0x142644F80, kTableByByte = 0x142644FF0;
constexpr uint64_t kMatchState = 0x116C, kMatchStep = 0x1554, kMatchNamed = 0x173C, kMatchHold = 0x1486;

struct Says {
  PesState& s;
  const uint64_t asker, match;
  uint32_t listed[11];
  bool plain;  // 0x140A59B20 asks by the ordering alone

  uint32_t Listed(int i) { return listed[i]; }
  int TableRank(uint32_t key) {
    const uint64_t table = Variant() != 0                          ? kTableVariant
                           : At<uint8_t>(asker + kVariantByte) == 1 ? kTableByByte
                                                                    : kTableUsual;
    return At<int32_t>(table + uint64_t(key) * 4);
  }
  int Variant() { return At<int32_t>(asker + kVariant); }
  bool Restarting() { return !plain && uint32_t(At<int32_t>(match + kMatchState) - 2) <= 1; }
  uint32_t Named(int n) { return At<uint32_t>(match + kMatchNamed + uint64_t(n) * 4); }
  bool Held(uint32_t man) {
    if (At<int32_t>(match + kMatchStep) != 5 || At<uint8_t>(match + kMatchHold) == 0) return false;
    return CallFromPesFrame<uint8_t>(s, pes_fn_140A3C1C0, match, man) != 255;
  }
};

template <bool kPlain>
void IsAmongTheFirst(PesState& s) {
  const uint64_t asker = s.gpr[RCX], match = kPlain ? 0 : s.gpr[R9], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int limit = int32_t(s.gpr[R8]);
  bool among = false;
  if (man <= 21) {
    s.gpr[RSP] = entry - (kPlain ? kPlainFrame : kFrame);
    Says says{s, asker, match, {}, kPlain};
    for (uint32_t& one : says.listed) one = 255;
    const uint64_t list = CallFromPesFrame<uint64_t>(s, pes_fn_140A40CA0, asker + (man < 11 ? kFirstSideList : kSecondSideList),
                                                     s.gpr[RSP] + kListAt, uint8_t(man >= 11), kWholeList);
    uint32_t count = At<uint32_t>(list);
    if (count > 11) count = 11;
    for (uint32_t i = 0; i < count; ++i) says.listed[i] = At<uint32_t>(list + 4 + uint64_t(i) * 4);
    among = pes::among_first::IsAmongTheFirst(says, man, limit);
    s.gpr[RSP] = entry;
  }
  s.gpr[RAX] = among;
}

}  // namespace

PES_REPLACE_ANSWERS(140A59CA0, IsAmongTheFirst<false>, 1)
PES_REPLACE_ANSWERS(140A59B20, IsAmongTheFirst<true>, 1)
