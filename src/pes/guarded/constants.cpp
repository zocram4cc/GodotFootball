// The numbers PES's men play by (classes constant::Defence, constant::Contact and so on). Each class reads its numbers in two ways: from a text by name
// (second entry of its table, readable in all of these) and from a packed record (third entry). A readable third entry (0x141E659A0 for AnimeAgingKick,
// 0x141E71DB0) gives 0 without a record; otherwise it copies every field at +8 and on from the same place of the record and gives 1. Where numbers come in
// groups (0x141E809D0, SetplayGuideGoalKick) the record holds a group's distance instead; the classes here have none: their second entries look up one
// name for each number. The size of a record is where the last field ends that the second entry writes.
#include "guarded.hpp"

using namespace pes::guarded;

namespace {

void ReadConstants(PesState& s, uint64_t bytes) {
  constexpr uint64_t kFields = 8;  // behind the table
  const uint64_t record = s.gpr[RDX];
  if (record) std::memcpy(reinterpret_cast<void*>(s.gpr[RCX] + kFields), reinterpret_cast<const void*>(record), bytes);
  s.gpr[RAX] = record != 0;
}

}  // namespace

PES_GUARDED(141E62E10) { ReadConstants(s, 0x30); }  // Matchup; by name: 0x141E62E70
PES_GUARDED(141E63F40) { ReadConstants(s, 0x0C); }  // Feint; 0x141E63F70
PES_GUARDED(141E64A10) { ReadConstants(s, 0x25); }  // AnimeAgingDribble; 0x141E64A60
PES_GUARDED(141E64C90) { ReadConstants(s, 0x14); }  // Sliding and MoveOnPass, of one shape; 0x141E645F0, 0x141E64CC0
PES_GUARDED(141E65B30) { ReadConstants(s, 0x2D); }  // PullAway; 0x141E65BA0
PES_GUARDED(141E67360) { ReadConstants(s, 0x90); }  // Defence; 0x141E67460
PES_GUARDED(141E6B830) { ReadConstants(s, 0x38); }  // AnimeAgingTrap; 0x141E6B890
PES_GUARDED(141E6BB80) { ReadConstants(s, 0x84); }  // DefenceCover; 0x141E6BC60
PES_GUARDED(141E6D750) { ReadConstants(s, 0x0C); }  // Freekick; 0x141E6D770
PES_GUARDED(141E6D8F0) { ReadConstants(s, 0x10); }  // Cursor; 0x141E6D920
PES_GUARDED(141E77F10) { ReadConstants(s, 0x48); }  // Avoid
PES_GUARDED(141E787C0) { ReadConstants(s, 0x38); }  // LineBreak
PES_GUARDED(141E78E00) { ReadConstants(s, 0x2C); }  // Injury
PES_GUARDED(141E7DE60) { ReadConstants(s, 0x48); }  // Contact

// Constructors of such classes, called by the makers in the list of files at 0x142B48CA0 (path, maker). Of the 234 makers all but these nine were run: each
// sets its class's table; the nine classes left over are given to the nine files by their names, and the sizes the makers ask for fit them. INF: zeros for
// the numbers, which the maker's caller 0x141E5E210 reads from the file's record right away.
namespace {
uint64_t Construct(uint64_t object, uint64_t table, uint64_t bytes) {
  std::memset(reinterpret_cast<void*>(object), 0, bytes);
  At<uint64_t>(object) = table;
  return object;
}
void Construct(PesState& s, uint64_t table, uint64_t bytes) { s.gpr[RAX] = Construct(s.gpr[RCX], table, bytes); }
}  // namespace

PES_GUARDED(141E73430) { Construct(s, 0x142B57448, 0x2F0); }  // match/ball.json: Ball
PES_GUARDED(141E81070) { Construct(s, 0x142B5D4B8, 0xF8); }   // match/cameraInplay.json: CameraInplay
PES_GUARDED(141E7EB50) { Construct(s, 0x142B5C678, 0x178); }  // match/pesSmart.json: PesSmart
PES_GUARDED(141E69F90) { Construct(s, 0x142B535D8, 0xD8); }   // player/flypass.json: Flypass
PES_GUARDED(141E61070) { Construct(s, 0x142B4EB38, 0xD8); }   // player/shoot.json: Shoot
PES_GUARDED(141E6E4F0) { Construct(s, 0x142B557B8, 0x1C8); }  // player/throughpass.json: Throughpass
PES_GUARDED(141E64120) { Construct(s, 0x142B4FF98, 0xF0); }   // team/combination.json: Combination
PES_GUARDED(141E76EA0) { Construct(s, 0x142B58418, 0xF0); }   // team/support.json: Support
// team/pullAway.json: PullAway. This one is the maker itself: memory of the kind 0x18, as all makers ask for.
void pes_fn_1403FB410(PesState& s);  // rcx: the kind's address, rdx: bytes, r8: 0
PES_GUARDED(141E65AD0) {
  constexpr uint64_t kPullAwayBytes = 0x38, kFrame = 0x30;
  constexpr uint32_t kKind = 0x18;
  s.gpr[RSP] -= kFrame;
  At<uint32_t>(s.gpr[RSP] + 0x28) = kKind;
  s.gpr[RCX] = s.gpr[RSP] + 0x28, s.gpr[RDX] = kPullAwayBytes, s.gpr[R8] = 0;
  pes_fn_1403FB410(s);
  s.gpr[RSP] += kFrame;
  if (s.gpr[RAX]) Construct(s.gpr[RAX], 0x142B50A68, kPullAwayBytes);
}
// Two more readers, found when all 234 were run on an empty record: these two alone asked for the check. One name for each number, as above.
PES_GUARDED(141E7DC20) { ReadConstants(s, 0x18); }  // InplayDemo; by name: seven numbers up to +0x20
PES_GUARDED(141E7CAD0) { ReadConstants(s, 0x1C); }  // Overlap; seven numbers up to +0x24
