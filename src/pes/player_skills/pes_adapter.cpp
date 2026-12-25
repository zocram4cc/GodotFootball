// Where the skills of ours meet PES: they go in where PES makes a man's row of the squad out of the save or the database, and some of them work by PES's
// own rule for a single player. Everything here knows PES's calling convention and addresses; nothing else in this directory does.
#include <utility>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "give.hpp"
#include "on_the_pitch.hpp"

// The seven parts PES makes a row of. INF, which part does what: the skills are 0x141FEA250, the playing styles 0x141FE9F40.
#define PES_ROW_PARTS(X) X(141FE9BA0) X(141FEA170) X(141FEA000) X(141FEA250) X(141FE9F40) X(141FE9E50) X(141FE9D00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_ROW_PARTS(DECLARE)
#undef DECLARE
// The four functions a goalkeeper goes by that ask whether he is M. Neuer, as PES has them.
#define PES_KEEPER_RULES(X) X(1409DF7D0) X(1409E0390) X(140585020) X(142104C90)
#define DECLARE_PES_OWN(va) void pes_generated_##va(PesState& s);
PES_KEEPER_RULES(DECLARE_PES_OWN)
#undef DECLARE_PES_OWN
// Which feint becomes of the one he is about to do: a finer one for who has the skills for it.
void pes_generated_1407D9570(PesState& s);
void pes_fn_140A489D0(PesState& s);
void pes_fn_140A3AF90(PesState& s);

namespace {

using namespace pes::player_skills;
using pes::carrier::Main;
using pes::carrier::SideOf;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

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

// --- Skills that work by PES's rule for one player

constexpr uint32_t kNeuer = 33185;
constexpr uint64_t kSquadManNumber = 0x118;                       // of a man of the squad: the number PES compares (0x140A62D90)

// RE-SHIM: while `rule` runs, PES takes the player for the one it made the rule for. Exact as long as the rule asks for nobody else's number: each of
// those used here holds one such question (docs/re/pes-re-special-players-decode.md, 7).
void As(uint32_t whom, uint32_t player, PesState& s, void (*rule)(PesState&)) {
  const PesState asked = s;
  const uint64_t squad = Call<uint64_t>(s, pes_fn_140A489D0, Main(), SideOf(player));
  uint32_t& number = At<uint32_t>(Call<uint64_t>(s, pes_fn_140A3AF90, squad, player) + kSquadManNumber);
  s = asked;
  const uint32_t his_own = std::exchange(number, whom);
  rule(s);
  number = his_own;
}

void KeeperRule(PesState& s, uint64_t him, void (*rule)(PesState&)) {
  constexpr uint64_t kPlayer = 0x04;
  const uint32_t player = At<uint32_t>(him + kPlayer);
  const PesState asked = s;
  const bool has_it = HasOnThePitch(s, player, Skill::kSweeperKeeper);
  s = asked;
  if (has_it) As(kNeuer, player, s, rule);
  else rule(s);
}
// How far out he stands, in two functions; clearing the ball; staying out afterwards.
void StandsOut(PesState& s) { KeeperRule(s, s.gpr[R8], pes_generated_1409DF7D0); }
void StandsOutFarther(PesState& s) { KeeperRule(s, s.gpr[R8], pes_generated_1409E0390); }
void Clears(PesState& s) { KeeperRule(s, s.gpr[RCX], pes_generated_140585020); }
void StaysOut(PesState& s) { KeeperRule(s, s.gpr[RDX], pes_generated_142104C90); }

// PES has two feints for Neymar, and for who has its skills 1, 2 and 3 together: kinds of its own in place of two others, one for each side (INF).
struct Feint {
  int32_t plain, fine;
};
constexpr Feint kNeymars[] = {{0x5B, 0x7F}, {0x5C, 0x80}};

// (., runner, kind, direction, variant): the kind
void ChooseFeint(PesState& s) {
  constexpr uint64_t kVariant = 0x28;  // the fifth argument, on the stack
  const int32_t kind = int32_t(s.gpr[R8]);
  for (const Feint& feint : kNeymars) {
    if (kind != feint.plain || At<int32_t>(s.gpr[RSP] + kVariant) != 0) continue;
    const PesState asked = s;
    const bool has_it = HasOnThePitch(s, uint32_t(pes::runner::RunnerOf(asked.gpr[RDX]).Number()), Skill::kFeintArtist);
    s = asked;
    if (!has_it) break;
    s.gpr[RAX] = uint32_t(feint.fine);
    return;
  }
  pes_generated_1407D9570(s);
}

}  // namespace

void pes::player_skills::HandOut(SkillList list) { g_list = std::move(list); }

PES_REPLACE(141FE9B00, MakeRow, {s.gpr[RDX], kRowBytes})
// Not PES_REPLACE: these are PES's own functions, with a question before them.
void pes_fn_1409DF7D0(PesState& s) { StandsOut(s); }
void pes_fn_1409E0390(PesState& s) { StandsOutFarther(s); }
void pes_fn_140585020(PesState& s) { Clears(s); }
void pes_fn_142104C90(PesState& s) { StaysOut(s); }
void pes_fn_1407D9570(PesState& s) { ChooseFeint(s); }
