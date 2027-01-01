// Can the other side get to a ball played on past a spot (0x140594470's rules)? No address of PES's here. Metres, degrees, metres a second.
#pragma once

namespace pes::spot_contest {

inline constexpr int kPoints = 5;
inline constexpr float kPointStep = 3.5f, kCone = 65.0f;
inline constexpr float kBallSpeed = 22.22222137451172f;  // 80 km/h

}  // namespace pes::spot_contest
