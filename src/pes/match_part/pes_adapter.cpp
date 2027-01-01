// Small ones of one corner of PES: 0x140505430, and the record setters 0x14050A8A0, 0x14050AE30, 0x14050B2B0, 0x14050C3C0.
#include <cstdint>

#include "../pes_replace.hpp"
#include "match_part.hpp"

void pes_fn_140A74E60(PesState& s);
void pes_fn_1404202D0(PesState& s);
void pes_fn_140A3C4B0(PesState& s);

namespace {

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

void PartOfTheHalf(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - 0x30;
  pes_fn_140A74E60(s);  // its argument is ours, untouched
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint32_t(pes::match_part::PartOfTheMinute(int32_t(s.gpr[RAX])));
}

void SetsTheRecord(PesState& s) {
  const uint64_t at = s.gpr[RCX];
  s.wr(at, s.gpr[RDX], 8);
  s.wr(at + 8, s.gpr[R8], 8);
  s.wr(at + 0x10, 255, 4);
  s.gpr[RAX] = at;
}

// Its end: the two tables of functions set, then PES's own end of the part at +0x3C8 (a jump).
void Ends(PesState& s) {
  const uint64_t at = s.gpr[RCX];
  s.wr(at, 0x1425C50F0ULL, 8);
  s.wr(at + 0x3C8, 0x142598058ULL, 8);
  s.gpr[RCX] = at + 0x3C8, s.gpr[RAX] = 0x142598058ULL;
  pes_fn_1404202D0(s);
}

void Binds(PesState& s) {
  const uint64_t at = s.gpr[RCX], bound = s.gpr[RDX];
  s.wr(at + 0x3B8, s.gpr[R8], 8);
  s.wr(at + 0x3C0, bound, 8);
  s.gpr[RCX] = bound + 0x6C;
  pes_fn_140A3C4B0(s);
}

void Unbinds(PesState& s) {
  s.wr(s.gpr[RCX] + 0x3B8, 0, 8);
  s.wr(s.gpr[RCX] + 0x3C0, 0, 8);
  s.gpr[RAX] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS(140505430, PartOfTheHalf, 4)
PES_REPLACE_ANSWERS(14050A8A0, SetsTheRecord, 8, {s.gpr[RCX], 20})
PES_REPLACE(14050AE30, Ends, {s.gpr[RCX], 8})
PES_REPLACE(14050B2B0, Binds, {s.gpr[RCX] + 0x3B8, 16})
PES_REPLACE(14050C3C0, Unbinds, {s.gpr[RCX] + 0x3B8, 16})
