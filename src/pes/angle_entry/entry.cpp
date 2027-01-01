#include "entry.hpp"

namespace pes::angle_entry {

int IndexOf(int row, float degrees, const Numbers& n) {
  constexpr float kTurn = 360;
  if (0.0f > degrees) {
    degrees += kTurn;
    if (0.0f > degrees) degrees += kTurn;
    else if (degrees >= kTurn) degrees -= kTurn;
  } else if (degrees >= kTurn) {
    degrees -= kTurn;
  }
  const int hundredths = int(degrees * 100);
  int direction = hundredths / n.hundredths;
  if (hundredths - direction * n.hundredths > n.hundredths / 2) ++direction;
  if (direction >= n.directions) direction -= n.directions;
  return (row < n.rows ? row : 0) * n.directions + direction;
}

}  // namespace pes::angle_entry
