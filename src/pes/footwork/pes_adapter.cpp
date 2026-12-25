// Where PES chooses a moving man's motion. Everything here knows PES's calling convention; nothing else in this directory does. What is known of
// the choice: docs/re/pes-re-anim-select.md 2.
#include "../pes_replace.hpp"
#include "direction.hpp"

namespace {

using namespace pes::footwork;

enum { RAX = 0, RDX = 2, R8 = 8, R9 = 9 };

// (speed interface, turn, direction now, narrow)
void DirectionOfATurn(PesState& s) { s.gpr[RAX] = uint32_t(DirectionOf(s.x_f32(1), Direction(int32_t(s.gpr[R8])), uint8_t(s.gpr[R9]))); }

// (speed interface, gait as ordered)
void GaitOfAnOrder(PesState& s) { s.gpr[RAX] = uint32_t(GaitOfOrder(int32_t(s.gpr[RDX]))); }

}  // namespace

PES_REPLACE_ANSWERS(1406B9B20, DirectionOfATurn, 4)
PES_REPLACE_ANSWERS(1406B8DE0, GaitOfAnOrder, 4)
