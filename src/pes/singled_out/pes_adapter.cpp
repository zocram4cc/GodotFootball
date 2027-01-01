// PES's 0x140A64260: (unused, a man) -> yes if one of the two picks of the table has him, or a listed man of the rules aims at him.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "entry.hpp"

#define PES_FUNCTIONS(X) X(14043B870) X(140A48910) X(140A6E320) X(140A489F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::singled_out;

enum { RAX = 0, RDX = 2, RSP = 4 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainTable = 0x180, kMainRules = 0x270, kTablePicks = 0x10E4, kRulesMen = 0x173C,
                   kDataAim = 0x1490;

bool SingledOut(PesState& s, uint32_t man) {
  uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t table = At<uint64_t>(main + kMainTable);
  const Entry* entries = &At<Entry>(table);
  if (man > 21) return false;
  const int own = Find(entries, man);
  if (own >= kEntries || entries[own].flag_0D != 0) return false;
  const int side = int32_t(man) >= 11 ? 1 : 0;
  for (int k = 0; k < kPicks; ++k) {
    const uint8_t pick = At<uint8_t>(table + kTablePicks + k);
    if (pick >= kEntries || entries[pick].off_06 != 0 || entries[pick].man > 21) continue;
    if (side != SideOfKind(entries[pick].kind)) continue;
    if (CallFromPesFrame<uint32_t>(s, pes_fn_14043B870, table, man) == pick) return true;  // OPEN what it finds
  }
  for (int k = 0; k < kPicks; ++k) {
    const uint32_t listed = At<uint32_t>(At<uint64_t>(main + kMainRules) + kRulesMen + 4 * k);
    if (listed > 21) continue;
    const int found = Find(entries, listed);
    if (found < kEntries && entries[found].flag_0D == 0) continue;
    const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, main, listed);
    if (CallFromPesFrame<bool>(s, pes_fn_140A6E320, int64_t(At<int8_t>(record + 1)))) {
      const uint64_t data = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, At<uint64_t>(kMatchMain), listed);
      if (At<uint32_t>(data + kDataAim) == man) return true;
    }
    main = At<uint64_t>(kMatchMain);
  }
  return false;
}

void IsSingledOut(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x38;
  const bool yes = SingledOut(s, man);
  s.gpr[RSP] += 0x38;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140A64260, IsSingledOut, 1)
