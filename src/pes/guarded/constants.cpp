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
