#include "direction.hpp"

namespace pes::footwork {

Direction DirectionOf(float turn, Direction now, bool narrow, const Numbers& numbers) {
  const auto& ends = narrow ? numbers.narrow : numbers.wide;
  const auto is_now = [&](int sector) { return sector < Numbers::kSectors && numbers.of_sector[sector] == now; };
  for (int i = 0; i < Numbers::kSectors; ++i) {
    const float from = is_now(i) ? ends[i] - numbers.holds_on : ends[i];
    const float to = is_now(i) ? ends[i + 1] + numbers.holds_on : is_now(i + 1) ? ends[i + 1] - numbers.holds_on : ends[i + 1];
    if (turn >= from && turn <= to) return numbers.of_sector[i];
  }
  return Direction::kLeft0;
}

int GaitOfOrder(int ordered) {
  constexpr int kSlowest = 1, kFastest = 4, kNone = -1;
  return ordered >= kSlowest && ordered <= kFastest ? ordered - kSlowest : kNone;
}

}  // namespace pes::footwork
