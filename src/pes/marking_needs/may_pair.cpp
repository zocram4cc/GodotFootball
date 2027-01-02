#include "may_pair.hpp"

#include <cmath>

namespace pes::marking_needs {

bool MayPair(PairQuestions& q, const Numbers& n, bool lone, bool urgent, int32_t restart) {
  if (!lone && !urgent && uint32_t(restart - 2) > 3) q.AskedAndNotUsed();
  if (q.Unfit()) return false;
  if (q.Does6D()) return false;
  const int32_t kind = q.Kind();
  if (kind == 0) return false;
  if (q.HeIsWideOutlet()) return true;
  const bool asked = q.Asks11();
  if (kind != 1 || urgent || q.StaysUp() || q.HeIsNamed()) return true;

  const float half = q.BoxHalfWidth();
  if (!(std::fabs(q.HisZ()) > half)) return true;
  const bool place_inside = half + n.place_wide_m > std::fabs(q.PlaceZ());
  if (!place_inside && !asked) return true;
  if (!(n.ball_within_m > std::fabs(q.BallX() - q.HisX()))) return true;
  return q.Threat() || !asked;
}

}  // namespace pes::marking_needs
