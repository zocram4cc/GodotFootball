// Objects a loaded match makes for itself: the sound's switches, the listener of the match's record, and the observers that write the record.
// Marked INF: the readable code and the captured match leave more than one answer.
#include <initializer_list>
#include <iterator>

#include "guarded.hpp"

using namespace pes::guarded;

namespace {

// app::sound::Match keeps at +0x10 which of its parts it makes (0x14143B6B0 asks one switch before making each part). The order of the switches is known
// from the readable getters: +0x0E Commentary, +0x0F PitchSound, +0x10 CrowdNoise, +0x11 Chant.
enum SoundParts : uint64_t {
  kSwitches = 0x0C,
  kStadiumAnnouncement = 0x12,  // INF against kSequence: both 1 in the captured match
  kSequence = 0x13,             // INF
  kSoundPartsBytes = 0x14,
};
void GetSwitch(PesState& s, uint64_t offset) { s.gpr[RAX] = At<uint8_t>(s.gpr[RCX] + offset); }
void GetSecondCopy(PesState& s, uint64_t offset) { s.gpr[RAX] = At<uint64_t>(s.gpr[RCX] + 0x10) + offset; }

// One observer of match::record::ObserverMatchStatus: its table, then its own words from +8 on. The tables are those of the captured match's object.
void MakeObserver(PesState& s, uint64_t table, std::initializer_list<uint32_t> words) {
  const uint64_t observer = s.gpr[RCX];
  At<uint64_t>(observer) = table;
  uint64_t at = observer + 8;
  for (const uint32_t word : words) {
    At<uint32_t>(at) = word;
    at += 4;
  }
  s.gpr[RAX] = observer;
}

}  // namespace

// Constructor of those switches (in app::sound::Match's own, 0x14143AD30): all on, as in the captured match. Nothing else sets them: 0x14143C3F0 only
// turns some off. The three words before them (language, 0, 0) are written by 0x14143C350 before anybody reads them.
PES_GUARDED(14143C300) {
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), 0, kSwitches);
  std::memset(reinterpret_cast<void*>(s.gpr[RCX] + kSwitches), 1, kSoundPartsBytes - kSwitches);
  s.gpr[RAX] = s.gpr[RCX];
}
// Getters asked before app::sound::ai::PAannouncement (+0x40) and app::sound::ai::Sequence (+0x50) are made. +0x12 goes to the announcements because
// 0x14143C3F0 turns it off together with the commentary and the chants.
PES_GUARDED(14143C480) { GetSwitch(s, kStadiumAnnouncement); }
PES_GUARDED(14143C4A0) { GetSwitch(s, kSequence); }
// The commentary's number (0 to 15) of a language (0 to 23): the reverse of the readable 0x1414964B0. English, language 0, is 1, as in the captured match.
// INF: 16 for a language without commentary, the first number 0x141453140 refuses. English never gets there.
PES_GUARDED(14143C4C0) {
  constexpr uint32_t kLanguageOfCommentary[] = {5, 0, 1, 2, 4, 3, 11, 10, 16, 13, 19, 20, 21, 22, 23, 6};
  uint32_t commentary = 0;
  while (commentary < std::size(kLanguageOfCommentary) && kLanguageOfCommentary[commentary] != uint32_t(s.gpr[RCX])) ++commentary;
  s.gpr[RAX] = commentary;
}

// Clear of ai::match::SubConceptSideChangeToWeakSide: step 0, three men 0xFF, time 0: what the method 0x1405654B0 sets back itself when the change is
// given up, what the sibling's Clear 0x14056C470 does, and what both captured objects have.
PES_GUARDED(140564660) {
  const uint64_t concept_ = s.gpr[RCX];
  At<uint32_t>(concept_ + 0x18) = 0;
  for (const uint64_t man : {0x1C, 0x20, 0x24}) At<uint32_t>(concept_ + man) = 0xFF;
  At<uint32_t>(concept_ + 0x28) = 0;
}
// Clear of the record the match's step object keeps at +0x7D0: the plain fields as its constructor 0x1404895F0 leaves them (the methods 0x14048AD20 and
// 0x14048B2B0 write them afterwards). INF: that it leaves the random numbers at +8 and the reference at +0x40 alone, which own no plain value.
PES_GUARDED(1404896A0) {
  const uint64_t record = s.gpr[RCX];
  At<uint32_t>(record) = 0;
  At<uint8_t>(record + 0x30) = 0;
  At<uint32_t>(record + 0x34) = 0;
  At<uint16_t>(record + 0x38) = 0;
}

// match::registry::Copy<T> keeps a counter and two of its T at +0x10; the second entry of its table returns the second T. Where that starts is where the
// readable commit function of the same class copies from: DemoInfo 0x140451010, RandomInfo 0x140435C50; ESports is destroyed (0x14042AEE0) as two of 12
// bytes, and the captured one holds the same three words twice. The readable 0x1404540F0 is CameraSettings' own.
PES_GUARDED(140454100) { GetSecondCopy(s, 0xBC); }  // DemoInfo
PES_GUARDED(14042AFF0) { GetSecondCopy(s, 0x10); }  // ESports
PES_GUARDED(141A0BE50) { GetSecondCopy(s, 0x20); }  // RandomInfo
// Setter of the 8-byte value at +0x10DC of a match record, handed over by address: the readable getter 0x140A556A0 gives it back the same way, and the
// caller 0x141FB9040 reads it with that one further on.
PES_GUARDED(140A57160) { At<uint64_t>(s.gpr[RCX] + 0x10DC) = At<uint64_t>(s.gpr[RDX]); }

// Two setters of the match settings object (constructor 0x1414C2D60). 0x141FE20A0 hands over a number, by address, whose "none" is the constructor's
// value of +0x148, and a word whose "none" is 0xFFFF; the readable getters 0x1414C33D0 and 0x1414C3170 are called together for the same pair.
PES_GUARDED(1414C4810) { At<uint32_t>(s.gpr[RCX] + 0x148) = At<uint32_t>(s.gpr[RDX]); }
PES_GUARDED(1414C4750) { At<uint16_t>(s.gpr[RCX] + 0x1B90) = uint16_t(s.gpr[RDX]); }
// One of three men's numbers in the team record of the application's data (+0x1836AB8), by index, written to rdx as its neighbour 0x1414D8550 does with
// the ten at +0xD68. INF: that it is the three at +0xD5C, the only numbers of the record no readable function returns. All men's numbers there are "none"
// (-1) in the captured match, which has no saved team of the user's, so another place among them would give the same. Asked only for such a team
// (0x141FDE570 in 0x141FCC050): no other match can go wrong by it.
PES_GUARDED(1414D8600) {
  constexpr uint32_t kMen = 3, kNone = ~0u;
  const uint32_t man = uint32_t(s.gpr[R8]);
  At<uint32_t>(s.gpr[RDX]) = man < kMen ? At<uint32_t>(s.gpr[RCX] + 0xD5C + man * 4) : kNone;
  s.gpr[RAX] = s.gpr[RDX];
}
// Constructor of one side's eleven shirt places in those settings (the first two members, 0x2C bytes each): 0x19 for "no man" in all eleven, as the
// readable 0x141FD9D80 sets both sides before it fills them, and as the captured object has them.
PES_GUARDED(1414C2D30) {
  constexpr uint32_t kNoMan = 0x19;
  for (uint64_t place = 0; place < 11; ++place) At<uint32_t>(s.gpr[RCX] + place * 4) = kNoMan;
  s.gpr[RAX] = s.gpr[RCX];
}
// Setter of the word at +0x36 of the settings a match is loaded from (application's state +0x35960). 0x140AA83xx and 0x140AED1xx call the readable getter
// 0x1414C0AB0 and then this one; the word before it, +0x34, has its own readable setter 0x1414C1F20, called right before this one in 0x141FBFBC0.
PES_GUARDED(1414C1BA0) { At<uint16_t>(s.gpr[RCX] + 0x36) = uint16_t(s.gpr[RDX]); }

// Constructor of the seconds at +0x48 of the object app::sound::Match's constructor makes (0x14144C810): its owner, whose lock the methods take, as in the
// sibling 0x14144C1A0, and a float the methods add to (0x141453F40), read (0x141453F90) and set (0x141453FE0): 0, as in the captured match.
PES_GUARDED(141453F30) {
  At<uint64_t>(s.gpr[RCX]) = s.gpr[RDX];
  At<float>(s.gpr[RCX] + 8) = 0.0f;
  s.gpr[RAX] = s.gpr[RCX];
}

// Constructor of the number at +0x58 of the same object: owner, and a word the methods read (0x14144C340) and set (0x14144C380). INF: 0, which hardly
// matters: 0x14143BC90 sets it when the match has stadium announcements, whose scripts are the ones that ask for it.
PES_GUARDED(14144C330) {
  At<uint64_t>(s.gpr[RCX]) = s.gpr[RDX];
  At<uint32_t>(s.gpr[RCX] + 8) = 0;
  s.gpr[RAX] = s.gpr[RCX];
}

// Constructor of the seven script files of the match's sound (0x348 bytes, 0x14144B900): seven texts, their sizes, seven blocks of 0x68 bytes with six
// tables each. Nothing loaded: the destructor 0x14144B3B0 frees every pointer that is not null, the text getter 0x14144BB50 takes size 0 for no text, and
// the loaders 0x14144BB80 and 0x14144BBF0 write all of a file's fields. INF: 0 for the blocks' last word, which the loader makes 1 or 2.
PES_GUARDED(14144B320) {
  constexpr uint64_t kScriptFilesBytes = 0x348;
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), 0, kScriptFilesBytes);
  s.gpr[RAX] = s.gpr[RCX];
}

// Constructor of two empty lists in the same sound's 0x141452E50, +0x23A90: the destructor 0x14146F920 frees the pointers at +0x08 and +0x28 when they are
// not null and clears three words after each. INF: +0x00 and +0x20, 0 in the captured object, which holds nothing but zeros.
PES_GUARDED(14146F8F0) {
  constexpr uint64_t kListsBytes = 0x40;
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), 0, kListsBytes);
  s.gpr[RAX] = s.gpr[RCX];
}

// Eleven counters start at 0: the readable neighbours add to one (0x1414DB780) and return one (0x1414DB790), both only below 11, and the caller
// 0x141401060 keeps its next field right behind the eleventh.
PES_GUARDED(1414DB7A0) {
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), 0, 11 * sizeof(uint32_t));
  s.gpr[RAX] = s.gpr[RCX];
}

// The sound's crowd scale (0, 1 or 2: 0x141485970 passes the setting "Def_Sound_Sys_Cheers_Scale" less one). 0x143700C40 is read by 0x141487CB0 and
// written by no readable code. The result is 0 for "done", as in the setters beside it, whose failures the caller counts. INF: that no value is refused.
PES_GUARDED(141488880) {
  At<uint32_t>(0x143700C40) = uint32_t(s.gpr[RCX]);
  s.gpr[RAX] = 0;
}

// Makes room for rdx more entries of 0x2C bytes in a list {first, end, end of room}: the readable 0x141F46060 does it for entries of 0xB0 bytes and ends in
// a jump to the function that moves them, 0x141F44EB0; 0x141F44A60 is the same function for 0x2C. The list 0x141F4A6D0 grows has such entries.
void pes_fn_141F44A60(PesState& s);
PES_GUARDED(141F45C30) {
  constexpr uint64_t kEntryBytes = 0x2C;
  const uint64_t list = s.gpr[RCX], more = s.gpr[RDX];
  const uint64_t first = At<uint64_t>(list), end = At<uint64_t>(list + 8), room_end = At<uint64_t>(list + 0x10);
  if ((room_end - end) / kEntryBytes >= more) return;
  const uint64_t room = (room_end - first) / kEntryBytes, half_more = room + room / 2, needed = (end - first) / kEntryBytes + more;
  s.gpr[RDX] = half_more >= needed ? half_more : needed;
  pes_fn_141F44A60(s);
}

// Deleting destructor of savesystembase::Manager::BgSaveLoadQueueData (0x18 bytes: table, a pointer it does not own, a number, a byte; 0x14142C280 makes
// it), queued when the crests of two new teams are loaded. Nothing to give back but itself, when bit 0 of rdx says so: as in 0x140A92440 and 0x14142BCE0.
void pes_fn_140227930(PesState& s);  // frees rcx, rdx bytes
PES_GUARDED(14142BCB0) {
  const uint64_t self = s.gpr[RCX];
  if (s.gpr[RDX] & 1) {
    s.gpr[RDX] = 0x18;
    pes_fn_140227930(s);
  }
  s.gpr[RAX] = self;
}

// Constructor of ten entries of 0x18 bytes in the application's state (+0x35780): number, four words "none", a switch; then the count and the entry last
// found. The readable Clear 0x1414D4E10 writes the entries and the count so, the readable search 0x1414D4EC0 sets "none found" to -1, and the captured
// one has nine untouched entries with these values.
PES_GUARDED(1414D4DF0) {
  constexpr uint64_t kEntries = 10, kEntryBytes = 0x18;
  constexpr uint32_t kEntry[] = {0, ~0u, ~0u, ~0u, ~0u, 0};
  const uint64_t list = s.gpr[RCX];
  for (uint64_t i = 0; i < kEntries; ++i) std::memcpy(reinterpret_cast<void*>(list + i * kEntryBytes), kEntry, sizeof kEntry);
  At<uint32_t>(list + 0xF0) = 0;
  At<uint32_t>(list + 0xF4) = ~0u;
  s.gpr[RAX] = list;
}

// match::RecordListener's setter of the match::BallControl the caller hands over (match::Match +0x7B0). The captured listener has it at +0x48; its
// neighbour 0x14042BC10 has set +0x40 (match::RecordControl) by then; this one does the same as it: the first object stays, and the listener counts as
// one of its holders (+8). Its destructor 0x14042B8E0 gives both back, so without the count BallControl was destroyed twice.
PES_GUARDED(14042BBF0) {
  uint64_t& ball_control = At<uint64_t>(s.gpr[RCX] + 0x48);
  if (ball_control) return;
  ball_control = s.gpr[RDX];
  ++At<uint32_t>(ball_control + 8);
}

// The constructors 0x140A0C580 calls for its observers. What the words mean is read from each one's own method (the second entry of its table), which
// compares them with the match and writes an event into the record when they differ.

// ObserverMatchPhase (0x140A14280): the phase last seen. INF: 0, before the first half, where every match starts; the captured match is in phase 1. Another
// value would add one event of phase 0 at the first frame: PES's record of a kick-off would show it, but the captured one has already dropped those.
PES_GUARDED(140A13260) { MakeObserver(s, 0x142640660, {0}); }
// ObserverMatchTime (0x140A143D0): the minute last written; the method itself sets it to -1 while the phase is 0.
PES_GUARDED(140A132A0) { MakeObserver(s, 0x142640688, {0xFFFFFFFF}); }
// ObserverKickerSelect (0x140A141C0): the method reads nothing of its own; 0 in the captured match.
PES_GUARDED(140A13240) { MakeObserver(s, 0x1426406B0, {0}); }
// ObserverRestartReady (0x140A14A20): a byte, "ready" as last seen: 0 in the captured match, and 1 would swallow the first restart.
PES_GUARDED(140A13340) {
  MakeObserver(s, 0x1426406D8, {});
  At<uint8_t>(s.gpr[RCX] + 8) = 0;
}
// ObserverFoul (0x140A13BC0): the state of play at the last frame, written at every frame; only 1 (in play) means something to it.
PES_GUARDED(140A131B0) { MakeObserver(s, 0x142640840, {0}); }
// ObserverGoalKickKind (0x140A13FA0): the kind, then the step: it knows steps 0 and 1 only, and step 0 writes the kind before step 1 reads it. The last
// word is 0 in the captured match and not read there.
PES_GUARDED(140A13220) { MakeObserver(s, 0x1426407A0, {0, 0, 0}); }
// ObserverFreeKickKind (0x140A13D20): the same method with the free kick's kind: kind, step.
PES_GUARDED(140A131D0) { MakeObserver(s, 0x1426407C8, {0, 0}); }
// ObserverEventPlayer (0x140A13A00): two men, then the step: step 0 writes both before step 1 reads them.
PES_GUARDED(140A13180) { MakeObserver(s, 0x142640818, {0, 0, 0}); }
// ObserverSetPlayActionDecide (0x140A14AC0): a byte, "already written"; the method clears it whenever no set play is ready.
PES_GUARDED(140A13360) {
  MakeObserver(s, 0x142640728, {});
  At<uint8_t>(s.gpr[RCX] + 8) = 0;
}
// ObserverFeint (0x140A15D30): man and feint last seen; 0xFF and 0x97 are what the method sets for "none", and what the captured match has.
PES_GUARDED(140A15480) { MakeObserver(s, 0x142640B90, {0xFF, 0x97}); }
// ObserverTransition (0x140A14D40): a byte, whether side 0's switch +0x255 was on when last seen. INF: 0 as in the captured match, whose
// record ends with the event of the switch going off. A wrong value would add one such event at the first frame.
PES_GUARDED(140A133C0) {
  MakeObserver(s, 0x142640700, {});
  At<uint8_t>(s.gpr[RCX] + 8) = 0;
}
// ObserverOffsideTrap (0x140A15E80): side, step, time, phase: step 0 (0x140A16B00) writes the others before step 1 reads them.
PES_GUARDED(140A154A0) { MakeObserver(s, 0x142640BB8, {0, 0, 0, 0}); }
// ObserverDemo (0x140A13750): three switches and two numbers, all 0 as the method leaves them when no scene plays and as the captured match has them.
PES_GUARDED(140A13150) { MakeObserver(s, 0x1426408B8, {0, 0, 0}); }

// match::Main (0x18 bytes): a fox::SharedObject whose count starts at 0, as in every readable class of that base; +0x10 is filled right after this by
// 0x14041E2C0. There is one, and 0x1436F3F90 names it (its destructor 0x14041E1B0 clears that).
PES_GUARDED(14041E180) {
  constexpr uint64_t kMainVtable = 0x142597020, kTheMain = 0x1436F3F90, kCount = 8, kMatch = 0x10;
  const uint64_t self = s.gpr[RCX];
  s.wr(self, kMainVtable, 8), s.wr(self + kCount, 0, 4), s.wr(self + kMatch, 0, 8), s.wr(kTheMain, self, 8);
  s.gpr[RAX] = self;
}
