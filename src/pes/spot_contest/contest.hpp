// Can the other side get to a ball played on past a spot (0x140594470's rules)? No address of PES's here. Metres, degrees, metres a second.
#pragma once

namespace pes::spot_contest {

inline constexpr int kPoints = 5;
inline constexpr float kPointStep = 3.5f, kCone = 65.0f;
inline constexpr float kBallSpeed = 22.22222328186035f;  // 80 km/h as PES has it, a last bit above 80 / 3.6

}  // namespace pes::spot_contest
