// The curve's best place where PES asks it: (the table, out, two places) -> out.
#include <cstdint>

#include "../pes_replace.hpp"
#include "curve.hpp"

namespace {

using namespace pes::curve_best;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

void CurveBest(PesState& s) {
  const uint64_t out = s.gpr[RDX];
  const float* places = reinterpret_cast<const float*>(s.gpr[R8]);
  *reinterpret_cast<Best*>(out) = BestBetween(*reinterpret_cast<const Table*>(s.gpr[RCX]), places[0], places[1], Numbers{});
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(1421396E0, CurveBest, 8, {s.gpr[RDX], 12})
