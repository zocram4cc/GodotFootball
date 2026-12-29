#include "pes_match_pads.hpp"

#include <algorithm>
#include <limits>
#include <sstream>
#include <utility>

#include "pes_match_addresses.hpp"
#include "pes_match_process.hpp"

namespace {

PadInput g_held;   // as ordered last
PadState g_shown;  // as PES reads it
bool g_ordered = false, g_feeds = false;
uint32_t g_which = 0;  // the controller the replay listens to: the scorers' (INF)

void Show(const PadInput& input) {
  if (std::exchange(g_shown.pad, input) != input) ++g_shown.packet;
}

// PES's input step (0x140402D80) lets the pads through while the game's window is in front, which this program has not.
void SetWindowInFront(bool front) {
  constexpr uint64_t kRoot = 0x14149A470, kWindowInFront = 0xB8;
  Store(CallPes(kRoot, {}) + kWindowInFront, uint8_t{front});
}

// Reads the controllers that are plugged in; PES's input step, a job of every frame, takes it from there. PES's whole round (0x141B5DB50) would ask
// DirectInput too.
void ReadPads() {
  constexpr uint64_t kDevices = 0x1437F0AF8, kXInputPart = 0x298, kReadAll = 0x141B5DFA0;
  CallPes(kReadAll, {At<uint64_t>(At<uint64_t>(kDevices) + kXInputPart)});
}

bool GoalReplayRuns() {
  constexpr uint8_t kReplays = 0x11, kHighlights = 2;
  constexpr uint64_t kKind = 0x2D;
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  return owner && At<uint8_t>(owner + kOwnerState) == kReplays && At<uint64_t>(owner + kOwnerReplay) && At<uint8_t>(owner + kKind) != kHighlights;
}

}  // namespace

bool TakePadOrder(const std::string& text) {
  std::istringstream words(text);
  std::string name, more;
  int buttons = 0, triggers[2] = {}, sticks[4] = {};
  if (!(words >> name >> buttons >> triggers[0] >> triggers[1] >> sticks[0] >> sticks[1] >> sticks[2] >> sticks[3]) || name != "pad" || words >> more) return false;
  const auto fits = [](int value, auto kind) { return value >= std::numeric_limits<decltype(kind)>::min() && value <= std::numeric_limits<decltype(kind)>::max(); };
  if (!fits(buttons, uint16_t{}) || !std::all_of(triggers, triggers + 2, [&](int v) { return fits(v, uint8_t{}); }) ||
      !std::all_of(sticks, sticks + 4, [&](int v) { return fits(v, int16_t{}); }))
    return false;
  g_held.buttons = uint16_t(buttons);
  std::copy(triggers, triggers + 2, g_held.triggers);
  std::copy(sticks, sticks + 4, g_held.sticks);
  return g_ordered = true;
}

PadState PadShown(uint32_t which) { return which == g_which ? g_shown : PadState{}; }

void FeedReplay() {
  const bool runs = g_ordered && GoalReplayRuns();
  if (!runs && !g_feeds) return;
  if (runs != g_feeds) SetWindowInFront(runs);
  g_feeds = runs;
  constexpr uint64_t kReplayPad = 0x09;
  if (runs) g_which = At<uint8_t>(At<uint64_t>(At<uint64_t>(kMatchOwner) + kOwnerReplay) + kReplayPad);
  Show(runs ? g_held : PadInput{});
  ReadPads();
}
