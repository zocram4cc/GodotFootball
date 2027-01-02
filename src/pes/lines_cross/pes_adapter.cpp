// Between PES's match and lines_cross.hpp (0x140A90D80). Whether the two stretches cross at all stays PES's question (0x140A900E0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "lines_cross.hpp"

void pes_fn_140A900E0(PesState& s);

namespace {

using pes::At;
using pes::Call;
using pes::lines_cross::Point;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x68, kFifth = 0x28;

// (room for the point, a, a's other end, b, b's other end)
void WhereTheyCross(PesState& s) {
  const uint64_t entry = s.gpr[RSP], out = s.gpr[RCX], a = s.gpr[RDX], a_to = s.gpr[R8], b = s.gpr[R9];
  const uint64_t b_to = At<uint64_t>(entry + kFifth);
  s.gpr[RSP] = entry - kFrame;
  bool meets = Call<bool>(s, pes_fn_140A900E0, a, a_to, b, b_to);
  s.gpr[RSP] = entry;
  Point point;
  if (meets) meets = pes::lines_cross::MeetingPoint(At<Point>(a), At<Point>(a_to), At<Point>(b), At<Point>(b_to), point);
  if (meets) {
    const float parts[3] = {point.x, point.y, point.z};
    for (int i = 0; i < 3; ++i) s.wr(out + 4 * i, std::bit_cast<uint32_t>(parts[i]), 4);
  }
  s.gpr[RAX] = meets;
}

}  // namespace

PES_REPLACE_ANSWERS(140A90D80, WhereTheyCross, 1, {s.gpr[RCX], 12})
