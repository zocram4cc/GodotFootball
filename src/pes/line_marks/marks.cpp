// See marks.hpp. Each place that wins sets how much it is trusted (the slack) and whether the allowance is the higher one: PES's own.
#include "marks.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::line_marks {
namespace {

struct Effect {
  float slack;  // negative: leave it
  int high;     // -1: leave it
};
constexpr Effect kEffects[10] = {{kSlackNear, -1}, {kSlackNear, -1}, {kSlackHigh, 1}, {kSlackHigh, 1}, {kSlackAhead, 0},
                                 {kSlackAhead, 0}, {-1.0f, 1},       {-1.0f, 1},      {kSlackHigh, 1}, {kSlackHigh, 1}};

}  // namespace

Mark Judge(Man& man, int8_t forward, float line, const Vec3& now, Vec3& out) {
  out = now;
  float slack = 0.0f;
  bool high = false;
  for (int k = 0; k < 10; ++k) {
    if (!man.Further(k, out, forward)) continue;
    if (kEffects[k].slack >= 0.0f) slack = kEffects[k].slack;
    if (kEffects[k].high >= 0) high = kEffects[k].high != 0;
  }
  const float from_line = std::fabs(out.x - line);
  const float allowance = high ? kAllowanceHigh : kAllowance;
  const float f = float(forward);
  if (!(f * out.x + slack <= f * line + allowance)) {
    if (kAtTheLine_m > from_line) return kPastAtLine;
    return from_line <= kByTheLine_m ? kPastNear : kPastFar;
  }
  return kAtTheLine_m > from_line ? kLevel : kNone;
}

}  // namespace pes::line_marks
