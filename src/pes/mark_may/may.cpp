// See may.hpp.
#include "may.hpp"

namespace pes::mark_may {

bool MayMark(Match& m) {
  if (m.Barred() || m.Run() == kNotThisRun) return false;
  const int32_t role = m.Role();
  if (role == kKeeper) return false;
  if (m.MustBeMarked()) return true;
  const bool concept_on = m.Concept();
  if (role != kTheRole || m.IsUrgent() || m.IsTheNamedDefender() || m.IsTheNamedTarget() || m.TargetCentral()) return true;
  if (!m.SpotCentral() && !concept_on) return true;
  return m.BallFar() || m.Also() || !concept_on;
}

}  // namespace pes::mark_may
