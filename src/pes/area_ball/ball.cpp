#include "ball.hpp"

#include <cmath>

namespace pes::area_ball {

bool InOurArea(Questions& q, const Numbers& n) {
  if (q.First() != n.of_ours) return false;
  if (q.At40() == n.at_once_a || q.At40() == n.at_once_b) return true;
  if (q.At1C() != n.looked_a && q.At1C() != n.looked_b) return false;
  q.Read();
  if (!(q.BoxHalfWidth() > std::fabs(q.BallAcross()))) return false;
  return -q.BoxLine() > q.BallAlong();
}

}  // namespace pes::area_ball
