// match::registry::MatchEnv: the conditions a match is played in. Two equal parts of 0x90 bytes; these set one part when a match is loaded
// (0x141FB9FB0, 0x141FC35B0). Which field a function sets is worked out from three things: what its caller hands over, the fields the caller sets
// itself in plain code around it, and the captured match, whose conditions PES loads again (off by one of these functions: another value there).
// Marked INF: the captured match has the same value in more than one place that fits.
#include "guarded.hpp"

using namespace pes::guarded;

namespace {

enum Field : uint64_t {
  kKind = 0x54,           // INF: what is left for 0x140A3F610
  kSwitch6D = 0x6D,
  kSwitch76 = 0x76,       // INF, read by 0x140A3F570
  kWeatherAtStart = 0x78, // INF against kWeather: both 1
  kWeather = 0x7C,        // 0x140453370 sets it during a match
  kPitch = 0x80,          // read by 0x140E4D520; in the same record, bit 5
  kNextGoalEnds = 0x84,   // INF: what is left for 0x140A3F5E0. Read by 0x140A3F580: set, the match is over after a goal (0x14044F8A0)
  // PES packs these two into bits 7 and 6 of a record (0x140A8A0D0) and hands the same bits to their setters when it loads one (0x141FDC530).
  kPuddles = 0x85,        // read by 0x140A3F560
  kPuddlesAtStart = 0x86, // read by 0x140A3F500
  kSwitch88 = 0x88,       // INF: 1 as made and 1 in the captured match
};
void SetWord(PesState& s, Field f) { At<uint32_t>(s.gpr[RCX] + f) = uint32_t(s.gpr[RDX]); }
void SetSwitch(PesState& s, Field f) { At<uint8_t>(s.gpr[RCX] + f) = uint8_t(s.gpr[RDX]); }

// The settings object the conditions come from: bytes of it, beside those its readable neighbours return (+0x1C, 1D, 1F, 2C, 2F, 32, 33).
void GetByte(PesState& s, uint64_t offset) { s.gpr[RAX] = At<uint8_t>(s.gpr[RCX] + offset); }

}  // namespace

PES_GUARDED(140A3F590) { SetWord(s, kPitch); }
PES_GUARDED(140A3F5B0) { SetSwitch(s, kSwitch88); }
PES_GUARDED(140A3F5C0) { SetSwitch(s, kSwitch76); }
PES_GUARDED(140A3F5D0) { SetSwitch(s, kPuddles); }
PES_GUARDED(140A3F5E0) { SetSwitch(s, kNextGoalEnds); }
PES_GUARDED(140A3F5F0) { SetSwitch(s, kSwitch6D); }
PES_GUARDED(140A3F600) { SetSwitch(s, kPuddlesAtStart); }
PES_GUARDED(140A3F610) { SetWord(s, kKind); }
PES_GUARDED(140A3F620) { SetWord(s, kWeather); }
PES_GUARDED(140A3F630) { SetWord(s, kWeatherAtStart); }

PES_GUARDED(141035550) { GetByte(s, 0x1E); }  // between the getter and the setter of +0x1F
PES_GUARDED(1414C1940) { GetByte(s, 0x2D); }  // INF: +0x2C and +0x2F are read around it, 2D and 2E are both 0
PES_GUARDED(1414C1970) { GetByte(s, 0x2E); }  // INF
PES_GUARDED(1414C1A00) { GetByte(s, 0x26); }  // INF: the only byte left that is 1, as kSwitch6D is
