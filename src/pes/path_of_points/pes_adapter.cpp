// 0x1405BC0C0 (thing, points, count): builds the path at thing + 0x68 through the points, leaving out one that lies on the next over the ground.
// With two or more left it is closed and cut (src/pes/curve_points); else it is emptied again. Asked by 0x1405BA6B0.
#include <cfloat>
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A76270) X(140A75030) X(1408E34A0) X(140A750A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kPath = 0x68;
constexpr float kAsIs = -1.f;  // of 0x140A75030 (INF: no speed or time given)

void BuildPath(PesState& s) {
  constexpr uint64_t kBelow = 0x58;  // a register and 0x50 bytes
  const uint64_t path = s.gpr[RCX] + kPath, points = s.gpr[RDX];
  const int last = int32_t(s.gpr[R8]) - 1;
  s.gpr[RSP] -= kBelow;
  Call(s, pes_fn_140A76270, path);
  int added = 0;
  for (int i = 0; i < last; ++i) {
    const uint64_t here = points + 12 * int64_t(i);
    const float x = At<float>(here) - At<float>(here + 12), z = At<float>(here + 8) - At<float>(here + 20);
    if (!(z * z + x * x >= FLT_EPSILON)) continue;
    Call(s, pes_fn_140A75030, path, here, kAsIs, 0);
    ++added;
  }
  Call(s, pes_fn_140A75030, path, points + 12 * int64_t(last), kAsIs, 0);
  if (added + 1 >= 2) Call(s, pes_fn_1408E34A0, path, uint8_t(1));
  s.gpr[RSP] += kBelow;
  // Both end in a jump: PES's frame is gone.
  if (added + 1 < 2)
    Call(s, pes_fn_140A76270, path);
  else
    Call(s, pes_fn_140A750A0, path);
}

}  // namespace

PES_REPLACE(1405BC0C0, BuildPath, {s.gpr[RCX] + kPath + 3, 0x110 - 3})
