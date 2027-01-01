// Between PES's memory and sort.hpp.
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "sort.hpp"

namespace {

enum Register { RCX = 1, RDX = 2 };

// (first, last)
void AskSort(PesState& s) {
  using pes::sort_by_distance::Nearest;
  pes::sort_by_distance::Sort(&pes::At<Nearest>(s.gpr[RCX]), &pes::At<Nearest>(s.gpr[RDX]));
}

}  // namespace

PES_REPLACE(140A79050, AskSort, {s.gpr[RCX], s.gpr[RDX] - s.gpr[RCX]})
