// Of PES's sound for a match (app::sound::Match): what lies behind the outside check.
#include "guarded.hpp"

using namespace pes::guarded;

// The name of a chant's base for a region (ChantBaseName.bin, kept at *0x143704818): 0x141491150 has found the row of the key, and which of the two
// kinds is wanted. A row is {key, first name, how many of kind 0, how many of kind 1}; the names follow the rows and one closing row, 24 bytes each.
// The capture's result fits the first name (its key 30000: row {30000, 41, 1, 0}, name 41). INF: how one of several is chosen, and a kind without any.
PES_GUARDED(141491440) {
  constexpr uint64_t kTable = 0x143704818, kRows = 0x10, kRowBytes = 0x10, kFirst = 4, kNameBytes = 24;
  const uint64_t table = At<uint64_t>(kTable);
  const int32_t row = int32_t(uint32_t(s.gpr[RCX])), rows = At<int32_t>(table + 8);
  if (row < 0 || row >= rows) {
    s.gpr[RAX] = ~0u;
    return;
  }
  const uint64_t names = table + kRows + kRowBytes * uint64_t(rows + 1);
  At<uint64_t>(s.gpr[R8]) = names + kNameBytes * At<uint32_t>(table + kRows + kRowBytes * uint64_t(row) + kFirst);
  s.gpr[RAX] = 0;
}

// Two questions about the match's competition (ecx, 0 to 0xC0), asked beside the readable 0x141E55D60 and 0x141E55FB0, whose yes has the same effect:
// 0x141441090 then takes another set of names for the sound's banks. RE-APPROX: which competitions it means is not known; no, as for a match outside of any.
PES_GUARDED(141E55E40) { s.gpr[RAX] = 0; }
PES_GUARDED(141E55E60) { s.gpr[RAX] = 0; }
