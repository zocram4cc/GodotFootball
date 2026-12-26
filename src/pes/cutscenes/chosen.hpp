// The cutscenes chosen in General Settings (the entrance and the full-time ceremony), as the match takes them. PES picks its scenes by the match's
// competition; a choice gives PES's two picking functions that competition while they pick, and then the chosen scene (docs/re/pes-re-cutscenes.md 9).
#pragma once
#include <cstdint>

namespace pes::cutscenes {

struct Scene {
  uint32_t code = 0;   // the scene of PES's table (table_ent.bin, table_end.bin); 0: PES chooses, as without a choice
  uint32_t cup = 0;    // the competition its cuts are picked for, by PES's number of the match's competition
  uint32_t stage = 0;  // and its round: 5 the final, 1 any other
};

// For the matches that follow.
void Choose(const Scene& entrance, const Scene& ending);

}  // namespace pes::cutscenes
