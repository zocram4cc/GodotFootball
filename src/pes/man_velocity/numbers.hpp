// The states of a man's motion that PES's 0x140A6C6D0 tells apart. Values are PES2021.exe's; what they mean is OPEN.
#pragma once

namespace pes::man_velocity {

inline constexpr int kFromAStand = 1, kSettingOff = 5;  // INF

}  // namespace pes::man_velocity
