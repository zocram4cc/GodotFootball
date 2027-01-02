// Between PES's match and entry.hpp: 0x14063DA00(row, degrees) -> the entry's address.
#include <bit>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "entry.hpp"

void pes_fn_141E5CA20(PesState& s);

namespace {

using namespace pes::angle_entry;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kTables = 0x1437F4808, kTable = 0x1C, kFirstEntry = 0x14, kEntryBytes = 0x34;

void Reads(PesState& s) {
  const int32_t row = int32_t(s.gpr[RCX]);
  const float degrees = s.x_f32(1);
  s.gpr[RSP] -= 0x38;  // PES's stack at its call
  const uint64_t table = pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5CA20, pes::At<uint64_t>(kTables), uint32_t(kTable));
  s.gpr[RSP] += 0x38;
  s.gpr[RAX] = table + kFirstEntry + uint64_t(uint32_t(IndexOf(row, degrees))) * kEntryBytes;  // PES widens the index without its sign
}

}  // namespace

PES_REPLACE_ANSWERS(14063DA00, Reads, 8, {s.gpr[RSP], 8})
