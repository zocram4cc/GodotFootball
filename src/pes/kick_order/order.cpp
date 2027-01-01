#include "order.hpp"

namespace pes::kick_order {

void Order(Questions& q, const Numbers& n) {
  int kind = n.kind;
  if ((q.Region() >> n.special_region_bit) & 1) {
    kind = n.kind_in_region;
    q.AimInRegion(kind);
  } else {
    q.AimAsAsked();
  }
  q.Send(kind);
}

}  // namespace pes::kick_order
