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

void Show(const PadInput& input) {
  if (std::exchange(g_shown.pad, input) != input) ++g_shown.packet;
}

// PES's larger text for its pads, with the button of Replay Control (19). The game puts it in place when the byte +0xBA of its root changes to 1,
// which the start of our saved matches never did.
void GivePadsAllButtons() {
  constexpr uint64_t kRoot = 0x14149A470, kLargerText = 0xBA, kRenewTexts = 0x140402D80;
  Store(CallPes(kRoot, {}) + kLargerText, uint8_t{1});
  CallPes(kRenewTexts, {});
}

// Reads the controllers that are plugged in. PES's whole round (0x141B5DB50) would ask DirectInput too.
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

PadState PadShown(uint32_t which) { return which == 0 ? g_shown : PadState{}; }

void FeedReplay() {
  const bool runs = g_ordered && GoalReplayRuns();
  if (!runs && !g_feeds) return;
  if (runs && !g_feeds) GivePadsAllButtons();
  g_feeds = runs;
  Show(runs ? g_held : PadInput{});
  ReadPads();
}
