// The player's controller, for PES's Replay Control (docs/re/pes-re-skip.md). PES sees it in a replay only (a goal's or the pause's), as the pad that replay listens to:
// in the match its presses would count as a coach's.
#pragma once
#include <cstdint>
#include <string>

struct PadInput {  // XINPUT_GAMEPAD
  uint16_t buttons = 0;
  uint8_t triggers[2] = {};
  int16_t sticks[4] = {};  // left x, y, right x, y; up is positive
  bool operator==(const PadInput&) const = default;
};
struct PadState {  // XINPUT_STATE
  uint32_t packet = 0;
  PadInput pad;
};
static_assert(sizeof(PadState) == 0x10);

// "pad BUTTONS LT RT LX LY RX RY": what is held from now on; false: it is no such order.
bool TakePadOrder(const std::string& text);
// What XInputGetState tells PES of a controller, 0 the first.
PadState PadShown(uint32_t which);
// Before a frame: lets PES read the controller while a replay runs, and once more behind it, at rest. Nothing before the first order.
void FeedReplay();
