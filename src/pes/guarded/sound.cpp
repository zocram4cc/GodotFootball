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

// Of the 99 conditions of the sound's trees (a table at 0x142952DA8, 24 bytes a row, called by 0x14144A190) these three questions end behind the check.
// 0x141E56200(competition), asked by 0x14147D3A0 (CheckCompetitionKindEx) only of one that is no league and no cup: a yes makes three kinds possible
// (CUP_PRE_KNOCKOUT_GL, CUP_QUALIFIER, CUP_QUALIFIER_NOT_PLAYOFF), of which only the commentary's trees ask. RE-APPROX: no.
PES_GUARDED(141E56200) { s.gpr[RAX] = 0; }
// 0x14147D6F0(...), the kinds 25 to 29 of a match in a cup. RE-APPROX: no.
PES_GUARDED(14147D6F0) { s.gpr[RAX] = 0; }
// CheckDerbyId: is this the derby with that number? The commentary asks. Its body is long enough for a table of pairs of clubs. RE-APPROX: no.
PES_GUARDED(141467170) { s.gpr[RAX] = 0; }

// CheckElapsedSecBackupEvent(arguments): have at most (or at least) so many seconds gone by since an event of the match? Kinds 0 to 3: shot, foul, restart,
// goal; the second argument counts back from the last one. Its neighbour 0x141457280 asks the same in minutes and is readable; this body is not, but it
// can be run in the emulator. RE-APPROX: asked there with 700 limits for one restart 504 frames old, it says no up to 9 s and yes from 10 s, which fits
// the frames between at PES's 54 a second, compared as a fraction. One case; events from before a break are not checked.
PES_GUARDED(141457410) {
  constexpr uint64_t kGame = 0x1436F3DC8, kMatchInfo = 0x270, kFrame = 0x1198, kRecords = 0xE0;
  constexpr uint64_t kListOfKind[] = {3, 4, 5, 10}, kListBytes = 0x1908, kCount = 0x1900, kNewest = 0x1904, kRecordBytes = 0x320, kInList = 8;
  constexpr uint64_t kGoals = 3;
  constexpr float kFramesPerSecond = 54;
  constexpr uint32_t kAtMost = 8, kAtLeast = 4, kNot = 0x20;
  const uint64_t arguments = s.gpr[RCX], store = At<uint64_t>(At<uint64_t>(arguments) + kRecords), info = At<uint64_t>(At<uint64_t>(kGame) + kMatchInfo);
  const auto kind = uint32_t(int32_t(At<float>(arguments + 0x08))), back = uint32_t(int32_t(At<float>(arguments + 0x0C)));
  const float seconds = At<float>(arguments + 0x10);
  const uint32_t how = At<uint32_t>(arguments + 0x20);
  s.gpr[RAX] = 0;
  if (!store || !info || kind >= kGoals) return;  // the goals lie in another list, which no tree of the crowd asks for
  const uint64_t list = store + kListOfKind[kind] * kListBytes;
  if (back >= At<uint32_t>(list + kCount)) return;
  const uint64_t record = list + (At<uint32_t>(list + kNewest) + kInList - back) % kInList * kRecordBytes;
  const float gone = float(At<int32_t>(info + kFrame) - At<int32_t>(record + 4)) / kFramesPerSecond;
  const bool yes = how & kAtMost ? gone <= seconds : how & kAtLeast ? gone >= seconds : gone == seconds;
  s.gpr[RAX] = yes != bool(how & kNot);
}
