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

// --- The match's competition (match::Main +0x2AD0). Its number, 0 to 217, is 0 in an exhibition, so of all this only the derby matters there: PES fills
// the number from a match of a league or a cup (0x141FC64E0) in a mode that has them. What each number is follows from PES's readable questions of the same
// family (0x141E552D0 to 0x141E56280), run over all 218, and from the names of the 33 kinds of competition the commentary asks for (0x1434F9A30).
void pes_fn_141E55D60(PesState& s);  // is it a cup, or a stage of one?
void pes_fn_141E55F20(PesState& s);  // is it a knock-out?
void pes_fn_141E55E70(PesState& s);  // (, 0) a group stage?
void pes_fn_141E56220(PesState& s);  // a qualifier?
void pes_fn_141E552D0(PesState& s);  // which stage it is: 9 a group stage of the finals, 10 the knock-out
void pes_fn_141E554B0(PesState& s);  // the competition a stage belongs to
void pes_fn_140A7F0B0(PesState& s);  // the number of the match's competition

namespace {

constexpr uint64_t kMain = 0x1436F3DC8, kMainCompetition = 0x2AD0;
constexpr uint32_t kCompetitions = 218;
constexpr uint64_t kSide = 0x28, kFirstValue = 0x08;  // of a condition: the side it asks about, the numbers in its brackets
uint64_t Competition() { return At<uint64_t>(At<uint64_t>(kMain) + kMainCompetition); }

uint32_t Ask(PesState& s, void (*question)(PesState&), uint64_t rcx, uint64_t rdx = 0) {
  constexpr uint64_t kReturnAndShadow = 8 + 0x20;
  s.gpr[RSP] -= kReturnAndShadow;
  s.gpr[RCX] = rcx, s.gpr[RDX] = rdx;
  question(s);
  s.gpr[RSP] += kReturnAndShadow;
  return uint32_t(s.gpr[RAX]);
}
bool Is(PesState& s, void (*question)(PesState&), uint32_t competition) { return Ask(s, question, competition) & 0xFF; }

bool HasGroupStage(PesState& s, uint32_t competition) {
  constexpr uint32_t kGroupStage = 9;
  const uint32_t whole = Ask(s, pes_fn_141E554B0, competition);
  for (uint32_t other = 0; other < kCompetitions; ++other)
    if (Ask(s, pes_fn_141E552D0, other) == kGroupStage && Ask(s, pes_fn_141E554B0, other) == whole) return true;
  return false;
}

}  // namespace

// The play-offs of the leagues with two half seasons (71, 72, 76, 77). CheckPlayoffLeagueVariousData (0x14146B950) asks for the three groups of play-offs
// one by one; 0x141E561D0 (promotion: 43, 47, 51, 102) and 0x141E561C0 (89, 98) are readable, 0x141E56180 is the first and this one together, and
// 0x141E55940 leaves just these four out of their two leagues.
PES_GUARDED(141E56200) {
  const uint32_t competition = uint32_t(s.gpr[RCX]);
  s.gpr[RAX] = competition == 71 || competition == 72 || competition == 76 || competition == 77;
}

// The music for the champions, "CP" or "LG" (0x141441090), of a competition without a stage: 1 to 7, which the readable questions for cups and leagues leave
// out. 6 is a league (0x141E55DE0 has it among the domestic ones). INF: that the others are the cups.
PES_GUARDED(141E55E40) {
  const uint32_t competition = uint32_t(s.gpr[RCX]);
  s.gpr[RAX] = competition >= 1 && competition <= 7 && competition != 6;
}
PES_GUARDED(141E55E60) { s.gpr[RAX] = uint32_t(s.gpr[RCX]) == 6; }

// CheckCompetitionKindEx(condition, kind, for the side's other match) for a cup, kinds 25 to 29; its sibling 0x14147D810 has 16 to 24. INF, by the names.
PES_GUARDED(14147D6F0) {
  enum Kind { kFinalStage = 25, kKnockoutAfterGroups, kKnockoutOnly, kKnockoutDecides3rd, kKnockoutNotFirstLeg };
  constexpr uint64_t kSides = 0xEB7C, kSideBytes = 0x2804, kSecondLeg = 0xC319;
  constexpr uint32_t kNone = 217;
  const uint64_t condition = s.gpr[RCX], match = Competition();
  const int kind = At<int32_t>(s.gpr[RDX]), side = At<int32_t>(condition + kSide);
  uint32_t competition = kNone;
  if (!(s.gpr[R8] & 0xFF)) competition = Ask(s, pes_fn_140A7F0B0, match);
  else if (side < 2) competition = At<uint32_t>(match + kSides + uint64_t(int64_t(side) * int64_t(kSideBytes)));
  const bool knockout = Is(s, pes_fn_141E55F20, competition);
  bool yes = false;
  switch (kind) {
    case kFinalStage: yes = Is(s, pes_fn_141E55D60, competition) && !Is(s, pes_fn_141E56220, competition); break;
    case kKnockoutAfterGroups: yes = knockout && HasGroupStage(s, competition); break;
    case kKnockoutOnly: yes = knockout && !HasGroupStage(s, competition); break;
    case kKnockoutDecides3rd: break;  // INF: where PES keeps whether the cup plays for the third place is not known; no
    case kKnockoutNotFirstLeg: yes = knockout && At<uint8_t>(match + kSecondLeg); break;  // as 0x14147D3A0 answers it for the play-offs
  }
  s.gpr[RAX] = yes;
}

// CheckDerbyId(number, 0): is this match the derby with that number? The numbers are those of PES's Derby.bin: 0x1414BB110 looks two clubs up in it, and
// 0x141FC6710 notes for the match that it is a derby, of which kind and which number. CheckImportanceMatch (0x141467E50) reads the first two there.
// Number 0 stands for any derby: the trees put it before the list of numbered ones. The second value is 1 only there, and is not read (INF).
PES_GUARDED(141467170) {
  constexpr uint64_t kIsDerby = 0xC31B, kNumber = 0xC320;
  const uint64_t match = Competition();
  const uint32_t asked = uint32_t(At<float>(s.gpr[RCX] + kFirstValue));
  s.gpr[RAX] = At<uint8_t>(match + kIsDerby) && (asked == 0 || asked == At<uint32_t>(match + kNumber));
}
