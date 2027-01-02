// Is a man's marker going forward with him (0x1405A9050's rules)? No address of PES's here. Metres, degrees.
#pragma once

namespace pes::marker_goes_along {

inline constexpr float kNarrowLength = 70.0f, kNarrowWidth = 5.0f, kWideLength = 44.0f, kWideWidth = 8.0f;  // lanes from the man, forward
inline constexpr float kManGoingForward = 55.0f, kMarkerGoingForward = 65.0f, kMarkerFacingAway = 85.0f;
inline constexpr float kAhead = 0.6944444444444444f, kSpeedsApart = 8000.0f, kPerHour = 3600.0f, kSideBySide_m = 0.6f, kSpeedsAlike = 5.0f;

}  // namespace pes::marker_goes_along
