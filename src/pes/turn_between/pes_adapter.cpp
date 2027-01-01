// 0x1405AEF10 as PES calls it: (pointer to from, pointer to to) -> float.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "turn.hpp"

namespace {

enum { RCX = 1, RDX = 2 };

void TurnBetween(PesState& s) {
  const pes::turn_between::Numbers numbers;
  s.set_x_f32(0, pes::turn_between::ShortTurn_deg(pes::At<float>(s.gpr[RCX]), pes::At<float>(s.gpr[RDX]), numbers));
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(1405AEF10, TurnBetween)
