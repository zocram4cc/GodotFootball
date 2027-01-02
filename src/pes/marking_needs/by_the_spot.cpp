#include "by_the_spot.hpp"

namespace pes::marking_needs {

bool OneAloneByTheSpot(AloneQuestions& q, const Numbers& n, uint32_t man, uint32_t given) {
  if (q.NotThisRestart()) return false;
  uint32_t first = 0xFF, second = 0xFF;
  for (int rank = 0; rank < 11; ++rank) {
    const uint32_t other = q.Nearest(rank);
    if (other > 21 || other == man) continue;
    if (first > 21) {
      first = other;
    } else {
      second = other;
      break;
    }
  }
  if (first > 21 || second > 21) return false;
  const float extra = given <= 21 ? n.alone_given_m : 0.0f;
  if (!(extra + n.alone_first_m > q.MetresFromSpot(first))) return false;
  return q.MetresFromSpot(second) > n.alone_second_m - extra;
}

}  // namespace pes::marking_needs
