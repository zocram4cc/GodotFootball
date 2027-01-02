// Where the ball is put for a restart (PES 0x14050D280), from where it left play. x runs along the pitch, z across; metres. The restarts are
// PES's numbers; their names are read from the places (INF).
#pragma once
#include <cstdint>


namespace pes::restart_spot {

enum Restart : uint32_t { kKickOff = 1, kThrowIn = 2, kGoalKick = 3, kCorner = 4, kDropped = 5, kPenalty = 6, kOther = 7 };

inline constexpr float kOffTheTouchline = 0.25f;
inline constexpr float kBeyondTheGoalArea = 0.699999988079071f, kGoalKickAside = 2.5999999046325684f;
inline constexpr float kCornerOutDegrees = 200.0f, kCornerInDegrees = 240.0f, kQuarter = 90.0f, kCornerArc = 0.8999999761581421f;
inline constexpr float kCornerOfNobodyIn = 0.30000001192092896f, kCornerOfNobodyAside = 0.800000011920929f;

// +1 for 0 and beyond, else -1.
inline float Side(float value) { return 0.0f <= value ? 1.0f : -1.0f; }

}  // namespace pes::restart_spot
