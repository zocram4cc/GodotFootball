// match::registry::MatchEnv: the conditions a match is played in. Two equal parts of 0x90 bytes; these set one part when a match is loaded
// (0x141FB9FB0, 0x141FC35B0), and two of them again when rain starts during the match (0x140453370). Which field a function sets is shown by a second
// place that handles the same value: PES's own readers, the record PES packs from the getters and unpacks into these setters, the menu's settings.
// Two fields with the same value in the captured match prove nothing: twice a guess made that way was wrong.
#include "guarded.hpp"

using namespace pes::guarded;

namespace {

enum Field : uint64_t {
  kSwitch6D = 0x6D,  // read by 0x140A73E80; 0x141FB1930 writes the same field in plain code
  kNoCards = 0x76,   // read by 0x140A3F570 (dive/, foul/). All callers pass 0
  // The menu's grass (0 long, 1 normal, 2 short) and pitch (0 dry, 1 normal, 2 wet; rain makes it 2). The loader hands them over in this order and reads
  // +0x78 and +0x7C back in the same (0x141FB9FB0), as the menu's settings and the match's statistics (0x140A0E940) have them.
  kGrass = 0x78,
  kPitch = 0x7C,
  // PES packs these three into bits 5, 7 and 6 of a record (0x140A8A0D0) and hands the same bits to their setters when it loads one (0x141FDC530).
  kRain = 0x80,    // 0 none, 1 it may start during the match, 2 from the start; read by 0x140E4D520
  kFalls = 0x85,   // rain or snow is falling; read by 0x140A3F560
  kSoaked = 0x86,  // rain from the start, or short grass on a wet pitch; read by 0x140A3F500
  kOverAfterAGoal = 0x84,  // read by 0x140A3F580 (0x14044F8A0). Its caller 0x141FC0460 sets it by the mode and clears extra time and shoot-out with it
  kSwitch88 = 0x88,        // the last byte without a setter; its reader 0x1412F6220 gets these conditions in 0x14047D660
  // A word, read by 0x14234E8E0 of these conditions (0x1420B59F0), and the only one without another setter. +0x54, where it was before, is one byte that
  // plain code switches on and off during the match (0x140447B50, 0x14087B440).
  kKind = 0x8C,
};
void SetWord(PesState& s, Field f) { At<uint32_t>(s.gpr[RCX] + f) = uint32_t(s.gpr[RDX]); }
void SetSwitch(PesState& s, Field f) { At<uint8_t>(s.gpr[RCX] + f) = uint8_t(s.gpr[RDX]); }

// The settings object the conditions come from: bytes of it, beside those its readable neighbours return (+0x1C, 1D, 1F, 2C, 2F, 32, 33).
void GetByte(PesState& s, uint64_t offset) { s.gpr[RAX] = At<uint8_t>(s.gpr[RCX] + offset); }

}  // namespace

PES_GUARDED(140A3F590) { SetWord(s, kRain); }
PES_GUARDED(140A3F5B0) { SetSwitch(s, kSwitch88); }
PES_GUARDED(140A3F5C0) { SetSwitch(s, kNoCards); }
PES_GUARDED(140A3F5D0) { SetSwitch(s, kFalls); }
PES_GUARDED(140A3F5E0) { SetSwitch(s, kOverAfterAGoal); }
PES_GUARDED(140A3F5F0) { SetSwitch(s, kSwitch6D); }
PES_GUARDED(140A3F600) { SetSwitch(s, kSoaked); }
PES_GUARDED(140A3F610) { SetWord(s, kKind); }
PES_GUARDED(140A3F620) { SetWord(s, kPitch); }
PES_GUARDED(140A3F630) { SetWord(s, kGrass); }

PES_GUARDED(141035550) { GetByte(s, 0x1E); }  // its setter 0x1410355D0 writes +0x1E
// For +0x68 and +0x69 of the conditions, which no readable code reads. INF: +0x2C and +0x2F are read around these two; 2D and 2E are both 0.
PES_GUARDED(1414C1940) { GetByte(s, 0x2D); }
PES_GUARDED(1414C1970) { GetByte(s, 0x2E); }
PES_GUARDED(1414C1A00) { GetByte(s, 0x26); }  // for kSwitch6D, 1 in PES's own match: every other byte of the settings that is 1 there has its own getter
