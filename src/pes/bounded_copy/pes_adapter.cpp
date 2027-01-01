// 0x140A6E730 as PES calls it: (to, from).
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "copy.hpp"

namespace {

void CopyInRange(PesState& s) { pes::bounded_copy::TakeWhatIsInRange(&pes::At<uint8_t>(s.gpr[1]), &pes::At<uint8_t>(s.gpr[2])); }

}  // namespace

PES_REPLACE(140A6E730, CopyInRange, {s.gpr[1], 12})
