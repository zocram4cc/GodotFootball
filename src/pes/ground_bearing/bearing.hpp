// The bearing of a direction on the ground (PES's rule). No address of PES's here; `radians_of` is PES's own arc tangent of (x, z).
#pragma once

namespace pes::ground_bearing {

// In degrees from 0 to 360. No direction at all is 0.
template <class Atan>
float BearingOf(float x, float z, Atan radians_of) {
  if (z == 0 && x == 0) return 0;
  constexpr float kFullTurnRadians = 6.2831854820251465f, kDegreesPerRadian = 57.2957763671875f, kFullTurn = 360.0f;
  float radians = radians_of(x, z);
  if (0 > radians) radians += kFullTurnRadians;
  const float degrees = radians * kDegreesPerRadian;
  if (0 > degrees) return degrees + kFullTurn;
  return degrees >= kFullTurn ? degrees - kFullTurn : degrees;
}

}  // namespace pes::ground_bearing
