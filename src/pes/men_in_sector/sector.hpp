// How many men stand, some frames on, in a piece of a ring seen from a point (0x140A4FBC0's rule). No address of PES's here. Metres, degrees.
#pragma once

namespace pes::men_in_sector {

inline constexpr float kAhead = 0.6944444444444444f;  // the velocity is predicted this many seconds over the frames of a second
inline constexpr float kHalf = 0.5f;                  // of the width, to each side of the bearing
inline constexpr int kBothSides = 2;

// Out only when the squared distance is at least the far one's square or at most the near one's (a distance that is no number passes).
inline bool InRing(float dx, float dz, float far, float near) {
  const float away = dz * dz + dx * dx;
  return !(away >= far * far) && !(near * near >= away);
}

}  // namespace pes::men_in_sector
