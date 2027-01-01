#include "set_role.hpp"

namespace pes::marking_needs {

namespace {

bool NamedOrSetMan(RoleQuestions& q) {
  if (q.IsNamed4B14()) return true;
  if (!q.HasSetPieceState()) return false;
  return q.IsNamed4B18() || q.Asks41CC0() || q.InSetMen();
}

}  // namespace

bool HasSetRole(RoleQuestions& q) {
  if (!q.InPlay()) {
    if (q.Asks63880()) return false;
    if (q.Asks533A0()) return NamedOrSetMan(q);
    return q.Asks510C10() && q.InSetMen();
  }
  return q.ThrowLike() && q.BallInRegion() && NamedOrSetMan(q);
}

}  // namespace pes::marking_needs
