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
// INF: 16 for a language without commentary, the first number 0x141453140 refuses.
PES_GUARDED(14143C4C0) {
  constexpr uint32_t kLanguageOfCommentary[] = {5, 0, 1, 2, 4, 3, 11, 10, 16, 13, 19, 20, 21, 22, 23, 6};
  uint32_t commentary = 0;
  while (commentary < std::size(kLanguageOfCommentary) && kLanguageOfCommentary[commentary] != uint32_t(s.gpr[RCX])) ++commentary;
  s.gpr[RAX] = commentary;
}

// match::RecordListener's setter of the match::BallControl the caller hands over (match::Match +0x7B0). The captured listener has it at +0x48; its
// neighbour 0x14042BC10 has set +0x40 (match::RecordControl) by then.
PES_GUARDED(14042BBF0) { At<uint64_t>(s.gpr[RCX] + 0x48) = s.gpr[RDX]; }

// The constructors 0x140A0C580 calls for its observers. What the words mean is read from each one's own method (the second entry of its table), which
// compares them with the match and writes an event into the record when they differ.

// ObserverMatchPhase (0x140A14280): the phase last seen. INF: 0, before the first half, where every match starts; the captured match is in phase 1.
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
// ObserverTransition (0x140A14D40): a byte, whether side 0's switch +0x255 was on when last seen. INF: 0 as in the captured match.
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
