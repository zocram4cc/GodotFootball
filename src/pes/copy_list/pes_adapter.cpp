// 0x140A77000: a library assignment of one list of two-byte entries to another (std::vector), no decision of a player.
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(1403FB5B0) X(140A78400) X(140A76F20) X(140C6A100) X(140A76F60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;

struct List {
  uint64_t first, last, end;
};

constexpr uint64_t kEntryBelow = 0x48;  // one register and 0x40 bytes

void Assign(PesState& s, List& to, const List& from) {
  if (&to == &from) return;
  if (from.first == from.last) {
    to.last = to.first;
    return;
  }
  const int64_t wanted = int64_t(from.last - from.first) >> 1, held = int64_t(to.last - to.first) >> 1;
  if (uint64_t(wanted) <= uint64_t(held)) {
    const uint64_t bytes = from.last - from.first;
    std::memmove(reinterpret_cast<void*>(to.first), reinterpret_cast<const void*>(from.first), bytes);
    to.last = to.first + 2 * uint64_t(int64_t(from.last - from.first) >> 1);
  } else if (uint64_t(wanted) <= uint64_t(int64_t(to.end - to.first) >> 1)) {
    const uint64_t middle = from.first + 2 * uint64_t(held);
    CallFromPesFrame<uint64_t>(s, pes_fn_140C6A100, from.first, middle, to.first);
    to.last = CallFromPesFrame<uint64_t>(s, pes_fn_140A76F60, middle, from.last, to.last, AddressOf(to), uint8_t(0), uint8_t(0));
  } else {
    if (to.first != 0) {
      uint32_t kind = 2;
      CallFromPesFrame(s, pes_fn_1403FB5B0, AddressOf(kind), to.first);
    }
    if (CallFromPesFrame<bool>(s, pes_fn_140A78400, AddressOf(to), int64_t(from.last - from.first) >> 1))
      to.last = CallFromPesFrame<uint64_t>(s, pes_fn_140A76F20, AddressOf(to), from.first, from.last, to.first);
  }
}

// The bytes that go into the block `to` already has: none when it takes a new one.
uint64_t KeptBytes(uint64_t to, uint64_t from) {
  const List &a = At<const List>(to), &b = At<const List>(from);
  return to != from && (b.last - b.first) >> 1 <= (a.end - a.first) >> 1 ? b.last - b.first : 0;
}

// (to, from) -> to
void CopyList(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
  const uint64_t to = s.gpr[RCX], from = s.gpr[RDX];
  s.gpr[RSP] -= kEntryBelow;
  Assign(s, At<List>(to), At<const List>(from));
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = to;
}

}  // namespace

PES_REPLACE_ANSWERS(140A77000, CopyList, 8, {s.gpr[1], 24}, {pes::At<uint64_t>(s.gpr[1]), KeptBytes(s.gpr[1], s.gpr[2])})
