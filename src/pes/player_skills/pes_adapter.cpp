// Where the skills of ours meet PES: they go in where PES makes a man's row of the squad out of the save or the database, and they work by PES's own
// rules for single players. PES asks a man's number, or whether he is number N; where it asks for a rule, a man with the card answers as the player the
// rule was made for. Everything here knows PES's calling convention and addresses; nothing else in this directory does. What is known of them:
// docs/re/pes-re-special-players.md.
#include <algorithm>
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
// PES's own of the functions replaced below.
void pes_generated_140A62D90(PesState& s);
void pes_generated_140A641D0(PesState& s);
void pes_generated_1406B3920(PesState& s);
void pes_generated_1406B3560(PesState& s);
void pes_generated_140A3B1F0(PesState& s);

namespace {

using namespace pes::player_skills;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// --- A man gets his skills

constexpr uint64_t kRowBytes = 0x50, kRowSkills = 0x40;

// Before the row stands the man's identity; its upper half is his number.
uint32_t PlayerOfRow(uint64_t row) {
  constexpr uint64_t kNumberBeforeRow = 4;
  return At<uint32_t>(row - kNumberBeforeRow);
}

// (maker, row, record, which)
void MakeRow(PesState& s) {
  const uint64_t maker = s.gpr[RCX], row = s.gpr[RDX], record = s.gpr[R8];
  const uint32_t which = uint32_t(s.gpr[R9]);
#define MAKE_PART(va) Call(s, pes_fn_##va, maker, row, record, which);
  PES_ROW_PARTS(MAKE_PART)
#undef MAKE_PART
  At<uint64_t>(row + kRowSkills) |= SkillsOf(PlayerOfRow(row));
}

// --- The places where PES asks for one player

constexpr uint32_t kBeckham = 815, kInzaghi = 972, kRobertoCarlos = 1624, kRomario = 1630, kRonaldinho = 1631, kCristiano = 4522, kFigo = 840,
                   kNoName = 2344, kNeuer = 33185, kDiegoSouza = 34873, kMarcelo = 34908, kNeymar = 40352, kInsigne = 46235, kIniesta = 114584,
                   kNedved = 990, kOutsideKicker = 3582, kRobben = 3997;

// A call, the player PES made the rule behind it for, and the skill that now counts like him. In the order of the addresses.
struct Place {
  uint32_t call;  // the low half of its address, 0x14...
  uint32_t number;
  Skill skill;
};
constexpr uint32_t At32(uint64_t va) { return uint32_t(va - 0x140000000); }
#define P(va, number, skill) {At32(va), number, Skill::skill}
constexpr Place kPlaces[] = {
    P(0x14047B163, kNeymar, kFeintArtist),       P(0x14054C575, kInzaghi, kLurker),            P(0x1405573A2, kInzaghi, kLurker),
    P(0x140563219, kInzaghi, kLurker),           P(0x14058629A, kNeuer, kSweeperKeeper),       P(0x1405948E2, kInzaghi, kLurker),
    P(0x1405A5B2B, kInzaghi, kLurker),           P(0x1405DC5C5, kInzaghi, kLurker),            P(0x1405F2165, kInzaghi, kLurker),
    P(0x14061ECF7, kInzaghi, kLurker),           P(0x14061EFEE, kInzaghi, kLurker),            P(0x1406419E6, kRobertoCarlos, kStormingFullBack),
    P(0x140641BDD, kRobertoCarlos, kStormingFullBack), P(0x1406639E7, kInzaghi, kLurker),      P(0x14066A3FB, kInzaghi, kLurker),
    P(0x14066D368, kInzaghi, kLurker),           P(0x14066DAF1, kInzaghi, kLurker),            P(0x1406F08F7, kFigo, kTurningLean),
    P(0x1406F5117, kFigo, kTurningLean),         P(0x1406F6623, kFigo, kTurningLean),          P(0x14071E5BE, kBeckham, kCurlMaster),
    P(0x14072702C, kCristiano, kStepMaster),     P(0x14072703B, kRonaldinho, kJogaBonito),     P(0x14074D42B, kNeuer, kSweeperKeeper),
    P(0x1407AC95D, kRonaldinho, kJogaBonito),    P(0x1407D9798, kRonaldinho, kJogaBonito),     P(0x1407D97DB, kRonaldinho, kJogaBonito),
    P(0x1407D981E, kRonaldinho, kJogaBonito),    P(0x1407D9861, kRonaldinho, kJogaBonito),     P(0x1407D98A1, kCristiano, kStepMaster),
    P(0x1407D98E0, kCristiano, kStepMaster),     P(0x1407D9CFE, kNeymar, kFeintArtist),        P(0x1407D9D64, kNeymar, kFeintArtist),
    P(0x1407DA269, kRonaldinho, kJogaBonito),    P(0x1407DA873, kRonaldinho, kJogaBonito),     P(0x1407DAB3B, kRonaldinho, kJogaBonito),
    P(0x1407DAE34, kRomario, kCutInTouch),       P(0x1407DB424, kRomario, kCutInTouch),        P(0x1407DDF64, kNeymar, kFeintArtist),
    P(0x1407DDF77, kMarcelo, kSoleTrap),          P(0x1407DDFAC, kRonaldinho, kJogaBonito),
    P(0x14080EA4F, kRobertoCarlos, kThunderFreeKick), P(0x14081CEC6, kRobertoCarlos, kThunderFreeKick),
    P(0x140823A60, kCristiano, kStepMaster),     P(0x14082E625, kRonaldinho, kJogaBonito),     P(0x14084D939, kDiegoSouza, kSombreroTouch),
    P(0x1408505B5, kRonaldinho, kJogaBonito),    P(0x14085068E, kCristiano, kStepMaster),      P(0x140850899, kRonaldinho, kJogaBonito),
    P(0x1408508C4, kMarcelo, kSoleTrap),         P(0x1408509CF, kIniesta, kRouletteTouch),     P(0x140850BF7, kRonaldinho, kJogaBonito),
    P(0x14085168A, kInsigne, kChapeauTouch),     P(0x14085EE49, kNoName, kRawStrike),          P(0x14095C5C5, kInzaghi, kLurker),
    P(0x14096010E, kInzaghi, kLurker),           P(0x140983ABD, kInzaghi, kLurker),            P(0x140985835, kInzaghi, kLurker),
    P(0x140988A9C, kInzaghi, kLurker),           P(0x14098EDD0, kInzaghi, kLurker),            P(0x1409945C0, kRobertoCarlos, kStormingFullBack),
    P(0x140995195, kRobertoCarlos, kStormingFullBack), P(0x1409AE211, kInzaghi, kLurker),      P(0x1409CD4E6, kInzaghi, kLurker),
    P(0x1409CD874, kInzaghi, kLurker),           P(0x1409DF929, kNeuer, kSweeperKeeper),       P(0x1409E062E, kNeuer, kSweeperKeeper),
    P(0x142106015, kNeuer, kSweeperKeeper),
};
#undef P
static_assert(std::ranges::is_sorted(kPlaces, {}, &Place::call));

// The call the function just entered returns behind. A call of PES's is five bytes.
uint32_t CallOf(const PesState& s) {
  constexpr uint64_t kCallBytes = 5;
  return At32(At<uint64_t>(s.gpr[RSP]) - kCallBytes);
}

const Place* PlaceOfCall(uint32_t call) {
  const auto* place = std::ranges::lower_bound(kPlaces, call, {}, &Place::call);
  return place != std::end(kPlaces) && place->call == call ? place : nullptr;
}

bool Holds(PesState& s, uint32_t player, Skill skill) {
  const PesState asked = s;
  const bool has_it = HasOnThePitch(s, player, skill);
  s = asked;
  return has_it;
}

// The two calls of 0x140478190 that ask the scorer's number to look up his goal celebration; the number is used for nothing else there.
constexpr uint32_t kAsksWhoseCelebration[] = {At32(0x14047826F), At32(0x1404782DB)};

// (teams, player on the pitch, flags): his number. 0x1406EA7B0, a man's own number, ends in a jump here, so its callers are seen too.
void Number(PesState& s) {
  const uint32_t call = NoneGiven() ? 0 : CallOf(s);
  const Place* place = call ? PlaceOfCall(call) : nullptr;
  const uint32_t player = uint32_t(s.gpr[RDX]);
  pes_generated_140A62D90(s);
  if (place) {
    if (Holds(s, player, place->skill)) s.gpr[RAX] = place->number;
  } else if (std::ranges::find(kAsksWhoseCelebration, call) != std::end(kAsksWhoseCelebration)) {
    if (const uint32_t whose = CelebrationOf(uint32_t(s.gpr[RAX]))) s.gpr[RAX] = whose;
  }
}

// (teams, player on the pitch, number): is he that player?
void IsThatPlayer(PesState& s) {
  const Place* place = NoneGiven() ? nullptr : PlaceOfCall(CallOf(s));
  const uint32_t player = uint32_t(s.gpr[RDX]), number = uint32_t(s.gpr[R8]);
  pes_generated_140A641D0(s);
  if (place && place->number == number && !uint8_t(s.gpr[RAX]) && Holds(s, player, place->skill)) s.gpr[RAX] = 1;
}

// (lists, player's number, kind): has he the special move of this kind? (Definedatatable.bin)
struct Move {
  uint32_t kind;
  Skill skill;
};
constexpr Move kMoves[] = {{1, Skill::kFeintArtist}, {2, Skill::kBoxCrosser},   {8, Skill::kEighthMove},
                           {17, Skill::kShowFall},   {18, Skill::kSwitchTurn},  {23, Skill::kCutInTouch}};

void HasSpecialMove(PesState& s) {
  const uint32_t number = uint32_t(s.gpr[RDX]), kind = uint32_t(s.gpr[R8]);
  pes_generated_1406B3920(s);
  const uint64_t skills = SkillsOf(number);
  for (const Move& move : kMoves)
    if (move.kind == kind && Has(skills, move.skill)) s.gpr[RAX] = 1;
}

// (lists, player's number, motion, list): the motion PES plays in its place for this player (Derivationdatatable.bin).
struct Namesake {
  Skill skill;
  uint32_t number;
};
constexpr Namesake kMotionsOf[] = {{Skill::kCurlMaster, kBeckham},   {Skill::kJogaBonito, kRonaldinho}, {Skill::kStepMaster, kCristiano},
                                   {Skill::kFeintArtist, kNeymar},   {Skill::kNedvedDrive, kNedved},    {Skill::kOutsideTouch, kOutsideKicker},
                                   {Skill::kRobbenDrive, kRobben}};

void OwnMotion(PesState& s) {
  const uint64_t skills = SkillsOf(uint32_t(s.gpr[RDX]));
  if (!skills) return pes_generated_1406B3560(s);
  const PesState asked = s;
  const uint32_t motion = uint32_t(s.gpr[R8]);
  for (const Namesake& one : kMotionsOf) {
    if (!Has(skills, one.skill)) continue;
    s = asked;
    s.gpr[RDX] = one.number;
    pes_generated_1406B3560(s);
    if (uint32_t(s.gpr[RAX]) != motion) return;
  }
  s = asked;
  pes_generated_1406B3560(s);
}

// --- The crowd's cue for a star

// (squads, out, man): his identity, written to out, which it returns; the upper half is his number. 0x14048A580 compares it with its stars'.
void Identity(PesState& s) {
  constexpr uint32_t kAsksForAStar = At32(0x14048A76C), kOneOfPesStars = 40323;
  const bool asks = !NoneGiven() && CallOf(s) == kAsksForAStar;
  pes_generated_140A3B1F0(s);
  if (!asks) return;
  constexpr uint64_t kNumber = 4;
  uint32_t& number = At<uint32_t>(s.gpr[RAX] + kNumber);
  if (IsStar(number)) number = kOneOfPesStars;
}

}  // namespace

PES_REPLACE(141FE9B00, MakeRow, {s.gpr[RDX], kRowBytes})
void pes_fn_140A62D90(PesState& s) { Number(s); }
void pes_fn_140A641D0(PesState& s) { IsThatPlayer(s); }
void pes_fn_1406B3920(PesState& s) { HasSpecialMove(s); }
void pes_fn_1406B3560(PesState& s) { OwnMotion(s); }
void pes_fn_140A3B1F0(PesState& s) { Identity(s); }
