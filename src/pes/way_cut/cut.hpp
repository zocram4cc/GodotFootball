// Does a man of the other side cut the way from one man to another (0x1405276C0's rules)? No address of PES's here. Lengths in metres, y is up.
#pragma once

namespace pes::way_cut {

inline constexpr float kAhead = 0.6944444444444444f;  // velocities are predicted this many seconds over the frames of a second
inline constexpr int kAbilitySlow = 10, kAbilityFast = 50;
inline constexpr float kFade = -40.0f;
inline constexpr float kFrontOfHim = 5.0f, kBehindHim = 3.0f, kShortest = 1.0f;
inline constexpr int kNoSwingFrom = 70;  // from this ability the men's own movement is not looked at

// How much of the row's number a pair earns: all of it up to 10, none from 50.
inline float Share(float ability) {
  if (kAbilitySlow >= ability) return 1.0f;
  if (!(ability >= kAbilityFast)) return (ability - kAbilityFast) / kFade;
  return 0.0f;
}
// The blocker's reach along the pitch, in front of him and behind, the less the more the pair earns.
inline float Reach(float of, float earned) {
  const float left = of - earned;
  return 0.0f > left ? 0.0f : left;
}
inline float AtLeastShortest(float length) { return kShortest > length ? kShortest : length; }

}  // namespace pes::way_cut
