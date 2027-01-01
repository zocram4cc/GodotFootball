// Between PES's match and lists.hpp. The sorting itself stays PES's: its three sorts need not agree on equals.
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "lists.hpp"

#define PES_FUNCTIONS(X) X(141E53540) X(140A79440) X(140A79240) X(140227930)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::carrier::AddressOf;
using namespace pes::ranked_men;

constexpr uint64_t kCompare = 0x140602040;  // PES's comparer, handed to its qsort
constexpr uint64_t kEntryBelow = 0xF8;      // three registers and 0xE0 bytes

void Tidy(PesState& s, Lists& lists, bool compact_already) {
  if (compact_already) {
    for (int t = 0; t < kTeams; ++t)
      if (lists.count[t] != 0)
        CallFromPesFrame(s, pes_fn_141E53540, AddressOf(lists.team[t]), uint32_t(lists.count[t]), 8, kCompare);
    return;
  }
  Ranked taken[kTeamSize];
  for (Ranked& entry : taken) entry = {kNobody, 0};
  if (lists.count[0] != 0) {
    const int n = TakeOut(lists.team[0], taken);
    CallFromPesFrame(s, pes_fn_140A79440, AddressOf(taken), AddressOf(taken) + 8 * n, uint8_t(0));
    for (int k = 0; k < n; ++k) lists.team[0][k] = taken[k];
  }
  if (lists.count[1] != 0) {
    const int n = TakeOut(lists.team[1], taken);
    if (n != 0) {
      // PES's room for the sort: it takes its own buffer and says half the length is enough.
      uint64_t room[5] = {0, 0, 0, uint64_t((n + 1) >> 1), 0};
      room[4] = AddressOf(room);
      uint64_t comparer = 0;
      CallFromPesFrame(s, pes_fn_140A79240, AddressOf(taken), AddressOf(taken) + 8 * n, int64_t(n), AddressOf(room), AddressOf(comparer));
      if (room[0] != 0) CallFromPesFrame(s, pes_fn_140227930, room[0]);
    }
    for (int k = 0; k < n; ++k) lists.team[1][k] = taken[k];
  }
}

// (lists, whether they are compact already)
void RankMen(PesState& s) {
  enum Register { RCX = 1, RDX = 2, RSP = 4 };
  Lists& lists = pes::At<Lists>(s.gpr[RCX]);
  const bool compact = uint8_t(s.gpr[RDX]) != 0;
  s.gpr[RSP] -= kEntryBelow;
  Tidy(s, lists, compact);
  NoteRanks(lists);
  s.gpr[RSP] += kEntryBelow;
}

}  // namespace

PES_REPLACE(140A79640, RankMen, {s.gpr[1], sizeof(pes::ranked_men::Lists)})
