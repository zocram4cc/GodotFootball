// 0x1406420B0(asked, player), asked by 0x140601580: PES answers no on every path. It looks at the man's speed against 32.7 km/h and finds the other
// side's entry in the list of the men nearest him (analysis + 0x22E4C), and uses neither. Nothing it calls writes memory or draws dice.
#include "../pes_replace.hpp"

namespace {

enum { RAX = 0 };

void AnswersNo(PesState& s) { s.gpr[RAX] &= ~uint64_t{0xFF}; }

}  // namespace

PES_REPLACE_ANSWERS(1406420B0, AnswersNo, 1, {s.gpr[1], 0x20})
