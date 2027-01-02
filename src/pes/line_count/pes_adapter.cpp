// Between PES's match and lines.hpp: 0x14063FA70(side, match, shape, line) counts the side's men on the pitch in one line, the goalkeeper left out.
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "lines.hpp"

namespace {

using namespace pes::line_count;
using pes::At;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };
constexpr uint64_t kShapeRoles = 0x3FB8;

void CountsTheLine(PesState& s) {
  const int32_t side = int32_t(s.gpr[RCX]);
  const uint64_t match = s.gpr[RDX], roles = s.gpr[R8] + kShapeRoles;
  const int32_t asked = int32_t(s.gpr[R9]);
  uint8_t count = 0;
  for (int i = 0; i < 11; ++i) {
    const uint32_t player = uint32_t(side) * 11 + uint32_t(i);
    if (player > 21 || At<uint8_t>(match + pes::defence::kMatchOnThePitch + player) == 0) continue;
    const int32_t role = At<int32_t>(roles + uint64_t(i) * 4);
    if (role != 0 && int32_t(LineOf(role)) == asked) ++count;
  }
  s.gpr[RAX] = count;
}

}  // namespace

PES_REPLACE_ANSWERS(14063FA70, CountsTheLine, 1, {s.gpr[R8] + kShapeRoles, 44})
