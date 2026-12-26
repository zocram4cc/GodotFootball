// Where the skills of ours meet PES: they go in where PES makes a man's row of the squad out of the save or the database, and most of them work by PES's
// own rule for a single player. Everything here knows PES's calling convention and addresses; nothing else in this directory does. What is known of
// them: docs/re/pes-re-special-players.md and pes-re-special-players-decode.md.
#include <utility>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "give.hpp"
#include "on_the_pitch.hpp"

// The seven parts PES makes a row of. INF, which part does what: the skills are 0x141FEA250, the playing styles 0x141FE9F40.
#define PES_ROW_PARTS(X) X(141FE9BA0) X(141FEA170) X(141FEA000) X(141FEA250) X(141FE9F40) X(141FE9E50) X(141FE9D00)

#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_ROW_PARTS(DECLARE)
DECLARE(140A489D0) DECLARE(140A3AF90)
#undef DECLARE
// PES's own of the functions replaced below.
void pes_generated_1409DF7D0(PesState& s);
void pes_generated_1409E0390(PesState& s);
void pes_generated_140585020(PesState& s);
void pes_generated_142104C90(PesState& s);
void pes_generated_14054C400(PesState& s);
void pes_generated_1405571C0(PesState& s);
void pes_generated_140563040(PesState& s);
void pes_generated_1405DC350(PesState& s);
void pes_generated_1405948D0(PesState& s);
void pes_generated_1405A5B20(PesState& s);
void pes_generated_140641690(PesState& s);
void pes_generated_140994090(PesState& s);
void pes_generated_140994C30(PesState& s);
void pes_generated_14080E9D0(PesState& s);
void pes_generated_14081CBE0(PesState& s);
void pes_generated_1407D9570(PesState& s);

namespace {

using namespace pes::player_skills;
using pes::At;
using pes::Call;
using pes::carrier::kPlayers;
using pes::carrier::Main;
using pes::carrier::SideOf;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

SkillList g_list;

// --- A man gets his skills

constexpr uint64_t kRowBytes = 0x50, kRowSkills = 0x40;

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

constexpr uint32_t kNeuer = 33185, kInzaghi = 972, kRobertoCarlos = 1624;

// The number PES compares (0x140A62D90).
uint32_t& NumberOf(PesState& s, uint32_t player) {
  constexpr uint64_t kSquadManNumber = 0x118;
  const uint64_t squad = Call<uint64_t>(s, pes_fn_140A489D0, Main(), SideOf(player));
  return At<uint32_t>(Call<uint64_t>(s, pes_fn_140A3AF90, squad, player) + kSquadManNumber);
}

// RE-SHIM: while `rule` runs, PES takes everybody who has the skill for the player it made the rule for. That is exact because nothing the rule asks
// depends on another player's number.
void ByTheRuleFor(uint32_t one, Skill skill, PesState& s, void (*rule)(PesState&)) {
  if (g_list.of_player.empty()) return rule(s);
  struct Borrowed {
    uint32_t* number;
    uint32_t his_own;
  } borrowed[kPlayers];
  int count = 0;
  const PesState asked = s;
  for (uint32_t player = 0; player < kPlayers; ++player) {
    if (!HasOnThePitch(s, player, skill)) continue;
    uint32_t& number = NumberOf(s, player);
    borrowed[count++] = {&number, std::exchange(number, one)};
  }
  s = asked;
  rule(s);
  while (count--) *borrowed[count].number = borrowed[count].his_own;
}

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

// PES's functions that ask for one player by his number, each for one only, and the skill that now counts like it.
// How far out he stands.
void pes_fn_1409DF7D0(PesState& s) { ByTheRuleFor(kNeuer, Skill::kSweeperKeeper, s, pes_generated_1409DF7D0); }
// The same, in a second place.
void pes_fn_1409E0390(PesState& s) { ByTheRuleFor(kNeuer, Skill::kSweeperKeeper, s, pes_generated_1409E0390); }
// Clears the ball, or keeps it in play.
void pes_fn_140585020(PesState& s) { ByTheRuleFor(kNeuer, Skill::kSweeperKeeper, s, pes_generated_140585020); }
// Stays out after a clearance.
void pes_fn_142104C90(PesState& s) { ByTheRuleFor(kNeuer, Skill::kSweeperKeeper, s, pes_generated_142104C90); }
// Three choices of a mate for a task: he, up front, is left out.
void pes_fn_14054C400(PesState& s) { ByTheRuleFor(kInzaghi, Skill::kLurker, s, pes_generated_14054C400); }
void pes_fn_1405571C0(PesState& s) { ByTheRuleFor(kInzaghi, Skill::kLurker, s, pes_generated_1405571C0); }
void pes_fn_140563040(PesState& s) { ByTheRuleFor(kInzaghi, Skill::kLurker, s, pes_generated_140563040); }
void pes_fn_1405DC350(PesState& s) { ByTheRuleFor(kInzaghi, Skill::kLurker, s, pes_generated_1405DC350); }
// Waits by the box.
void pes_fn_1405948D0(PesState& s) { ByTheRuleFor(kInzaghi, Skill::kLurker, s, pes_generated_1405948D0); }
// May always start his run.
void pes_fn_1405A5B20(PesState& s) { ByTheRuleFor(kInzaghi, Skill::kLurker, s, pes_generated_1405A5B20); }
// Overtakes the man with the ball, two questions.
void pes_fn_140641690(PesState& s) { ByTheRuleFor(kRobertoCarlos, Skill::kStormingFullBack, s, pes_generated_140641690); }
// INF: where he runs while he does.
void pes_fn_140994090(PesState& s) { ByTheRuleFor(kRobertoCarlos, Skill::kStormingFullBack, s, pes_generated_140994090); }
void pes_fn_140994C30(PesState& s) { ByTheRuleFor(kRobertoCarlos, Skill::kStormingFullBack, s, pes_generated_140994C30); }
// The speed of a free kick at goal.
void pes_fn_14080E9D0(PesState& s) { ByTheRuleFor(kRobertoCarlos, Skill::kThunderFreeKick, s, pes_generated_14080E9D0); }
// Its spin with the outside of the foot.
void pes_fn_14081CBE0(PesState& s) { ByTheRuleFor(kRobertoCarlos, Skill::kThunderFreeKick, s, pes_generated_14081CBE0); }
// Which feint he does.
void pes_fn_1407D9570(PesState& s) { ChooseFeint(s); }
