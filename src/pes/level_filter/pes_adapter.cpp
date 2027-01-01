// 0x140A781E0 (rcx a table of a level per number, rdx where to, r8 a list of numbers, r9b the least level): the numbers of the list whose level
// (none noted counts as 100) is at least that. UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A7C260) X(140541580) X(140A7C420) X(1415A1708) X(140A77000) X(1403FB5B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
// A list: its first 128 numbers in itself, the further ones in a block of its own.
constexpr uint64_t kInPlace = 0x80, kMoreAt = 0x108, kCount = 0x100, kInPlaceBytes = 0x100, kListBytes = 0x120, kLevels = 0x10;
constexpr uint8_t kNoLevel = 0xFF, kDefaultLevel = 100;
constexpr uint32_t kBlockKind = 2;  // handed to the freeing of the further block
constexpr uint64_t kStack = 0x188;

void Filter(PesState& s, uint64_t levels, uint64_t to, uint64_t from, uint8_t least) {
  alignas(16) uint8_t kept[kListBytes];
  const uint64_t list = reinterpret_cast<uint64_t>(kept);
  CallFromPesFrame(s, pes_fn_140A7C260, list);
  for (int32_t k = 0; k < CallFromPesFrame<int32_t>(s, pes_fn_140541580, from); ++k) {
    const uint64_t entry = uint64_t(k) < kInPlace ? from + 2 * uint64_t(k) : At<uint64_t>(from + kMoreAt) + 2 * (uint64_t(k) - kInPlace);
    const int64_t number = At<int16_t>(entry);
    const uint8_t noted = At<uint8_t>(levels + number + kLevels);
    if (least > (noted != kNoLevel ? noted : kDefaultLevel)) continue;
    CallFromPesFrame(s, pes_fn_140A7C420, list, uint64_t(number));
  }
  CallFromPesFrame(s, pes_fn_1415A1708, to, list, kInPlaceBytes);
  At<uint32_t>(to + kCount) = At<uint32_t>(list + kCount);
  CallFromPesFrame(s, pes_fn_140A77000, to + kMoreAt, list + kMoreAt);
  const uint64_t block = At<uint64_t>(list + kMoreAt);
  if (block) {
    uint32_t kind = kBlockKind;
    CallFromPesFrame(s, pes_fn_1403FB5B0, reinterpret_cast<uint64_t>(&kind), block);
  }
}

void LevelFilter(PesState& s) {
  const uint64_t levels = s.gpr[RCX], to = s.gpr[RDX], from = s.gpr[R8], entry = s.gpr[RSP];
  const uint8_t least = uint8_t(s.gpr[R9]);
  s.gpr[RSP] = entry - kStack;
  Filter(s, levels, to, from, least);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(140A781E0, LevelFilter, {s.gpr[RDX], kCount + 4})
