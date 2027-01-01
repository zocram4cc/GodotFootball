// A place in the goal to aim at (0x1421373A0 asks; a penalty by its look). One of nine from the ball's side of the pitch: left, middle, right by low, half
// height, high; three quarters of the way to the post and the bar. A pad's buttons, if 0x140A43110 gives any, take its place.
#pragma once
#include <cstdint>

namespace pes::support_place {

enum class Across { kPlus, kMiddle, kMinus };
enum class Height { kLow, kHalf, kHigh };
struct GoalAim {
  Across across;
  Height height;
};
inline constexpr float kBallRadius = 0.1086859330534935f, kOfTheWayToThePost = 0.75f;
inline constexpr uint32_t kLowBits = 1040551332u;  // PES's height of a low one, as the float's bits

// Bit 16 one side, bit 24 the other, neither the middle; bit 0 low, else bit 8 high, else half.
inline GoalAim AimOfButtons(uint64_t buttons) {
  const Across across = buttons >> 16 & 1 ? Across::kPlus : buttons >> 24 & 1 ? Across::kMinus : Across::kMiddle;
  const Height height = buttons & 1 ? Height::kLow : buttons >> 8 & 1 ? Height::kHigh : Height::kHalf;
  return {across, height};
}

}  // namespace pes::support_place
