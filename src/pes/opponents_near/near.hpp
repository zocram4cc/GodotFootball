// How many of the other side will be near a man when both have run on (0x140A4E250's rule). No address of PES's in the rules.
#pragma once

namespace pes::opponents_near {

inline constexpr float kAhead = 0.6944444444444444f;  // the velocity is predicted this many seconds over the frames of a second

// Places in metres along and across the pitch, velocities per frame.
struct Moving {
  float x, z, vx, vz;
};
// Both run on so many frames. Near unless the distance is at least `within` (so a distance that is no number counts).
inline bool NearThen(const Moving& him, const Moving& other, float frames, float within) {
  const float dx = (frames * him.vx + him.x) - (frames * other.vx + other.x);
  const float dz = (frames * him.vz + him.z) - (frames * other.vz + other.z);
  return !(dz * dz + dx * dx >= within * within);
}

}  // namespace pes::opponents_near
