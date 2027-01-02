// Between PES's match and curve.hpp (0x140A603C0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "curve.hpp"

namespace {

enum { RCX = 1, RDX = 2 };
constexpr uint64_t kCurves = 0x142645A40;  // in PES's program

// (where the level stands, which curve) -> its value
void ValueAtLevel(PesState& s) {
  const int curve = int32_t(s.gpr[RDX]);
  // PES reads the level only for a curve it has.
  const int level = uint32_t(curve) < 34 ? pes::At<int32_t>(s.gpr[RCX]) : 0;
  s.set_x_f32(0, pes::level_curve::At(&pes::At<pes::level_curve::Curve>(kCurves), curve, level));
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140A603C0, ValueAtLevel)
