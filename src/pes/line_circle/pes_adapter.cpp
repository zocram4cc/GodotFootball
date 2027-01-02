// Between PES's match and crossings.hpp (0x140A907C0): (enters, leaves, from, to, centre, radius) -> how many.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "crossings.hpp"

namespace {

using pes::At;
using pes::line_circle::Point;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

void Crossings(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RAX] = uint32_t(pes::line_circle::Crossings(At<float>(s.gpr[RCX]), At<float>(s.gpr[RDX]), At<Point>(s.gpr[R8]), At<Point>(s.gpr[R9]),
                                                    At<Point>(At<uint64_t>(entry + 0x28)), At<float>(entry + 0x30), {}));
}

}  // namespace

PES_REPLACE_ANSWERS(140A907C0, Crossings, 4, {s.gpr[RCX], 4}, {s.gpr[RDX], 4})
