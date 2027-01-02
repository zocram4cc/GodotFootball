#include "wide_outlet.hpp"

namespace pes::marking_needs {

bool IsWideOutlet(OutletQuestions& q, const Numbers& n) {
  if (q.NoSuchEvent() || q.TakerGone()) return false;
  if (q.TakerFromBall2() > n.outlet_taker_m2) return false;
  if (q.TooLongAgo(n.outlet_seconds)) return false;
  q.Read();
  const float inside = q.Asks62850() ? n.outlet_inside_m : 0.0f;
  const float off = q.HisOff();
  if (q.BoxHalfWidth() - inside > off) return false;
  const float line = q.BoxLine() - n.outlet_short_m - inside;
  return !(line > q.HisOn());  // PES: not above, which a value that is no number passes
}

}  // namespace pes::marking_needs
