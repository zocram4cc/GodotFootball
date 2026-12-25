// Where PES makes a man's row of the squad out of the save or the database: his abilities, his skills, his styles. Everything here knows PES's calling
// convention and addresses; nothing else in this directory does.
#include <utility>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "give.hpp"

// The seven parts PES makes a row of. INF, which part does what: the skills are 0x141FEA250, the playing styles 0x141FE9F40.
#define PES_ROW_PARTS(X) X(141FE9BA0) X(141FEA170) X(141FEA000) X(141FEA250) X(141FE9F40) X(141FE9E50) X(141FE9D00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_ROW_PARTS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::player_skills;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kRowBytes = 0x50, kRowSkills = 0x40;

SkillList g_list;

// Before the row stands the man's identity; its upper half is his number, with two bits that say how he was made (0x141FE40CF takes them off).
uint32_t PlayerOfRow(uint64_t row) {
  constexpr uint64_t kNumberBeforeRow = 4;
  constexpr uint32_t kNumber = 0x800BFFFF;
  return At<uint32_t>(row - kNumberBeforeRow) & kNumber;
}

// (maker, row, record, which)
void MakeRow(PesState& s) {
  const uint64_t maker = s.gpr[RCX], row = s.gpr[RDX], record = s.gpr[R8];
  const uint32_t which = uint32_t(s.gpr[R9]);
#define MAKE_PART(va) Call(s, pes_fn_##va, maker, row, record, which);
  PES_ROW_PARTS(MAKE_PART)
#undef MAKE_PART
  if (const auto has = g_list.of_player.find(PlayerOfRow(row)); has != g_list.of_player.end()) At<uint64_t>(row + kRowSkills) |= has->second;
}

}  // namespace

void pes::player_skills::HandOut(SkillList list) { g_list = std::move(list); }

PES_REPLACE(141FE9B00, MakeRow, {s.gpr[RDX], kRowBytes})
