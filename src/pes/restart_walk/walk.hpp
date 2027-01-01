// A man's way towards his place at a restart, no more than so many frames of walking at a time (0x140929610's rules). No address of PES's here.
// x along the pitch, z across, metres.
#pragma once

namespace pes::restart_walk {

inline constexpr float kWalk = 16000.0f, kPerHour = 3600.0f, kPercent = 100.0f;  // 16 km/h, in metres a frame

inline float Within(float v, float half) { return -half > v ? -half : v > half ? half : v; }
// `share` of the way from `from` to `to`, by PES's sum.
inline float Part(float from, float to, float frames, float whole) { return (to - from) * (frames * kPercent / whole) / kPercent + from; }

}  // namespace pes::restart_walk
