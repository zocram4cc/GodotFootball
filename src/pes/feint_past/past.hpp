// The move past a man from near standing (0x14212CC20's rules). No address of PES's here. Lengths in metres, turns in degrees.
#pragma once

namespace pes::feint_past {

inline constexpr float kFreeBehind = 900.0f;  // of the analysis' measure that way
inline constexpr float kFarFromSpot = 16.0f, kSpotAbove = 0.5f, kFacingSpot = 100.0f;
inline constexpr float kSlow = 15.0f, kOtherSlow = 20.0f;  // speeds as 0x140477130 gives them
inline constexpr float kDeepPoint = 5.0f, kOtherOffLine = 30.0f, kAngleLeast = 45.0f, kAngleMost = 100.0f;
inline constexpr float kOtherFarthest = 16.0f, kOtherNearest = 4.0f, kSameWay = 90.0f, kOtherMoving = 20.0f;
inline constexpr float kAside = 80.0f;
inline constexpr int kMove = 4, kKind = 0xC;  // what is asked for

struct Move {
  float bearing;
  bool straight;  // the turned bearing was 0, so the way itself is taken
};
// Turned 80 degrees off the way, against the side he moves to of it.
inline Move Aside(float way, float moving_off_by) {
  float turned = way - (0.0f > moving_off_by ? -1.0f : 1.0f) * kAside;
  if (0.0f > turned) {
    turned += 360.0f;
  } else if (turned >= 360.0f) {
    turned -= 360.0f;
  }
  return turned > 0.0f ? Move{turned, false} : Move{way, true};
}

}  // namespace pes::feint_past
