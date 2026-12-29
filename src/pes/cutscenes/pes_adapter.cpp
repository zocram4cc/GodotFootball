// Where the chosen cutscenes meet PES. PES's own two pickers run as always: the scene one (0x1423F0AE0 entrances, 0x141F608F0 endings) and, for
// each cut of the scene, the condition evaluator (0x141F4D2F0) that picks the trophy, boards and flags by competition and round. With a choice, all
// of them are given the chosen competition while they run, and the chosen scene's number takes the place of the one PES picked. PES's question
// "is there a ceremony?" (0x1404879B0), which an exhibition answers with no, is answered yes when a side has won.
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "chosen.hpp"

void pes_fn_141E554B0(PesState& s);  // (competition) -> the family PES's cuts name it by
void pes_fn_141F51180(PesState& s);  // (context, competition id): PES's number and family of it, into the context
void pes_generated_1423F0AE0(PesState& s);
void pes_generated_141F608F0(PesState& s);
void pes_generated_141F4D2F0(PesState& s);
void pes_generated_1404879B0(PesState& s);

namespace {

using pes::At;
using pes::Call;
using pes::cutscenes::Scene;

enum { RAX = 0, RCX = 1, RDI = 7, R8 = 8, R9 = 9 };

Scene g_entrance, g_ending;
uint32_t g_winner = 2;  // of the match a chosen ceremony plays after: 0 home, 1 away

// fixdemo's context, what the pickers read the match from (0x141F500D0).
constexpr uint64_t kContextSlot = 0x1437F5D50, kCompetitionId = 0x516E, kCompetition = 0x5170, kFamily = 0x5174, kRound = 0x5179, kPlayersSide = 0x51D8;
constexpr uint32_t kEntranceCategory = 1, kEndingCategory = 7;

// Entrances: 0x10001 is the loading screen's scene, 0x10033 PES's "none".
constexpr uint32_t kEntranceLoading = 0x10001, kNoEntrance = 0x10033;
// Endings (table_end.bin): the plain ceremony and its form after a shoot-out, which PES's picker turns into the competition's.
constexpr uint32_t kCeremony = 0x70001, kCeremonyAfterShootout = 0x70002, kRunnersUp = 0x7001F, kRelegation = 0x70024, kRetirement = 0x70027;

// The scenes of table_end.bin whose next one is their form after a shoot-out.
bool HasShootoutScene(uint32_t scene) {
  switch (scene) {
    case 0x70001: case 0x70003: case 0x70005: case 0x70007: case 0x7000A: case 0x7000C: case 0x7000E: case 0x70010: case 0x70012: case 0x70014:
    case 0x70018: case 0x7001F: case 0x70021: case 0x70028: return true;
    default: return false;
  }
}

uint32_t FamilyOf(PesState& s, uint32_t competition) {
  uint64_t registers[16];  // the picker's arguments are in them
  std::memcpy(registers, s.gpr, sizeof registers);
  const uint32_t family = Call<uint32_t>(s, pes_fn_141E554B0, competition);
  std::memcpy(s.gpr, registers, sizeof registers);
  return family;
}

// The competition, its family and its round as the pickers read them: the chosen ones for the life of this object.
class CompetitionSwap {
 public:
  CompetitionSwap(PesState& s, uint64_t context, const Scene& pick) : context_(pick.code ? context : 0) {
    if (!context_) return;
    competition_ = At<uint32_t>(context_ + kCompetition), family_ = At<uint32_t>(context_ + kFamily), round_ = At<uint8_t>(context_ + kRound);
    Put(pick.cup, FamilyOf(s, pick.cup), uint8_t(pick.stage));
  }
  CompetitionSwap(const CompetitionSwap&) = delete;
  ~CompetitionSwap() {
    if (context_) Put(competition_, family_, round_);
  }

 private:
  void Put(uint32_t competition, uint32_t family, uint8_t round) const {
    At<uint32_t>(context_ + kCompetition) = competition, At<uint32_t>(context_ + kFamily) = family, At<uint8_t>(context_ + kRound) = round;
  }
  uint64_t context_;
  uint32_t competition_ = 0, family_ = 0;
  uint8_t round_ = 0;
};

// Both pickers of scenes hold the number of the scene they pick behind their +8.
uint32_t& PickedScene(uint64_t picker) { return At<uint32_t>(At<uint64_t>(picker + 8)); }

// The side that has won the match, 2 when neither.
uint32_t Winner(bool shootout) {
  uint32_t home, away;
  if (shootout) {  // the kicks, as PES decides it by them (0x1404878F0)
    constexpr uint64_t kGameSlot = 0x1436F3DC8, kMatchRecord = 0x310, kKicks = 0x18, kFirst = 0x164;
    const uint64_t record = At<uint64_t>(At<uint64_t>(kGameSlot) + kMatchRecord);
    const uint32_t first = At<uint32_t>(record + kFirst);
    home = first < 2 ? At<uint32_t>(record + kKicks + 4 * first) : 0;
    away = At<uint32_t>(record + kKicks + (first == 0 ? 4 : 0));
  } else {  // the goals on PES's scoreboard
    constexpr uint64_t kMenuSlot = 0x1436F9B38, kMenuScreens = 0x58, kScreenRecord = 0x1818, kScore = 0x9E;
    const uint64_t score = At<uint64_t>(At<uint64_t>(kMenuSlot) + kMenuScreens) + kScreenRecord + kScore;
    home = At<uint8_t>(score), away = At<uint8_t>(score + 1);
  }
  return home == away ? 2 : home > away ? 0 : 1;
}

// 0x14252E6F0 writes PES's number of the match's competition into the context (rdi) and leaves it in ecx. The image holds only a stub of
// it that answers 0x22, the AFC Champions League, for every match: every walk-in had that cup's arch, mat and flags. PES's own setter,
// 0x141F51180, gives the number of the competition the context already holds (+0x516E, from PES's start).
void SetCompetition(PesState& s) {
  const uint64_t context = s.gpr[RDI];
  pes::Call(s, pes_fn_141F51180, context, At<uint16_t>(context + kCompetitionId));
  s.gpr[RCX] = At<uint32_t>(context + kCompetition);
}

}  // namespace

PES_REPLACE_ORDERS(14252E6F0, SetCompetition, {0, 0})

namespace pes::cutscenes {

void Choose(const Scene& entrance, const Scene& ending) { g_entrance = entrance, g_ending = ending; }

}  // namespace pes::cutscenes

// (context, accepted, key, category, static only)
void pes_fn_141F4D2F0(PesState& s) {
  const uint32_t category = uint32_t(s.gpr[R9]);
  const Scene none;
  const CompetitionSwap swap(s, s.gpr[RCX], category == kEntranceCategory ? g_entrance : category == kEndingCategory ? g_ending : none);
  pes_generated_141F4D2F0(s);
}

// (picker): PES picks only for a scene asked as "any entrance".
void pes_fn_1423F0AE0(PesState& s) {
  uint32_t& scene = PickedScene(s.gpr[RCX]);
  const uint32_t asked = scene;
  const CompetitionSwap swap(s, At<uint64_t>(kContextSlot), g_entrance);
  pes_generated_1423F0AE0(s);
  if (g_entrance.code && scene != asked && scene > kEntranceLoading && scene != kNoEntrance) scene = g_entrance.code;
}

// (picker)
void pes_fn_141F608F0(PesState& s) {
  uint32_t& scene = PickedScene(s.gpr[RCX]);
  const uint32_t asked = scene;
  const uint64_t context = At<uint64_t>(kContextSlot);
  const CompetitionSwap swap(s, context, g_ending);
  // The retiring man is one of the side the player holds: here one of the winners.
  const bool retirement = context && g_ending.code == kRetirement && g_winner < 2;
  const uint32_t players_side = retirement ? At<uint32_t>(context + kPlayersSide) : 0;
  if (retirement) At<uint32_t>(context + kPlayersSide) = g_winner;
  pes_generated_141F608F0(s);
  if (retirement) At<uint32_t>(context + kPlayersSide) = players_side;
  if (g_ending.code && (asked == kCeremony || asked == kCeremonyAfterShootout || asked == kRetirement))
    scene = g_ending.code + (asked == kCeremonyAfterShootout && HasShootoutScene(g_ending.code));
}

// (builder, request, result, after a shoot-out) -> the ceremony's scene, 0 for none
void pes_fn_1404879B0(PesState& s) {
  constexpr uint64_t kSide = 0x200, kSideFlags = 0x208;
  const uint64_t result = s.gpr[R8];
  const bool shootout = uint8_t(s.gpr[R9]) != 0;
  pes_generated_1404879B0(s);
  if (!g_ending.code || uint32_t(s.gpr[RAX])) return;
  const uint32_t winner = Winner(shootout);
  if (winner > 1) return;
  g_winner = winner;
  // The side the scene is about: PES's own guess here depends on who holds a pad.
  At<uint32_t>(result + kSide) = winner ^ uint32_t(g_ending.code == kRunnersUp || g_ending.code == kRelegation);
  At<uint32_t>(result + kSideFlags + 4 * winner) |= 1;  // as PES marks a trophy shown
  s.gpr[RAX] = g_ending.code == kRetirement ? kRetirement : kCeremony + shootout;
}
