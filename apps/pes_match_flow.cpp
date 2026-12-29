#include "pes_match_flow.hpp"

#include <cstdio>
#include <functional>
#include <utility>

#include "pes_match_addresses.hpp"
#include "pes_match_answers.hpp"
#include "pes_match_coach.hpp"
#include "pes/pes_call.hpp"

namespace {

constexpr uint64_t kFadeTick = 0x141F16540;                              // (fade, xmm1 = seconds)
// The owner's state 0x13 is the break between two periods; in its step 2 the scene runs behind the menu until the menus say that theirs is closed.
constexpr uint8_t kBreak = 0x13, kBreakWaits = 2;
constexpr int kBreakShown_frames = 10 * 60;  // ours, for a run nobody watches (BreaksWait)
// Highlights: the break menu's button (0x1404D1E36) sends this to the owner, which makes its replay's kind 2 and ends the break's menu; the replay
// (state 0x11) plays its clips over and over until it is ended, then comes back to the break. The byte +0x2C (setter 0x140A59F80) is read by
// 0x141FDB520: 1 ends the clip that plays, 6 ends them all, as PES's "return" of the replay does (0x141FDAAAF).
constexpr uint32_t kShowHighlights = 0x1050037;
constexpr uint8_t kReplay = 0x11, kHighlightsKind = 2, kNextClip = 1, kEndReplay = 6;
constexpr uint64_t kOwnerReplayKind = 0x2D, kOwnerReplayEnds = 0x2C;

bool g_replay_skip = false;  // the skip button is down for the replay during this frame

}  // namespace

bool InBreak() {
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  return owner && At<uint8_t>(owner + kOwnerState) == kBreak;
}

bool WaitsAtBreak() { return InBreak() && At<uint8_t>(At<uint64_t>(kMatchOwner) + kOwnerStep) == kBreakWaits; }

Fades ScreenFades() {
  constexpr uint64_t kScreens = 0x1437F5CA8, kFades = 0x18;
  constexpr size_t kKinds = 5;
  Fades fades{};
  if (const uint64_t screens = At<uint64_t>(kScreens))
    for (size_t i = 0; i < fades.size(); ++i) fades[i] = At<uint64_t>(At<uint64_t>(screens + i / kKinds * 8) + kFades + i % kKinds * 8);
  return fades;
}

// One frame of PES's. Its drawing (0x141F17B70) ticks the cross-fades; one tick more than PES's would halve them and bare a new scene's first frames.
// Ticked here: a wipe, which PES holds until its film has played (it does not play in this program; the replay waits for the end), and a fade PES
// did not draw.
void WithFades(const std::function<void()>& frame) {
  const Fades fades = ScreenFades();
  std::array<std::pair<int32_t, float>, std::tuple_size_v<Fades>> before;
  for (size_t i = 0; i < fades.size(); ++i)
    if (fades[i]) before[i] = {At<int32_t>(fades[i] + kFadeState), At<float>(fades[i] + kFadeElapsed_s)};
  frame();
  for (size_t i = 0; i < fades.size(); ++i)
    if (fades[i] && (At<uint64_t>(fades[i]) == kWipeVtable || before[i] == std::pair(At<int32_t>(fades[i] + kFadeState), At<float>(fades[i] + kFadeElapsed_s))))
      Run({kFadeTick, fades[i], g_capture.gpr[RDX], kDrawStep_s});
  g_replay_skip = false;
}

void RunFrame(const Call& frame) {
  WithFades([&] { Run(frame); });
}

// From the kick-off's state to the last one before a match is taken down (0x15): there its owner takes kLeaveMatch.
bool MatchRuns() {
  constexpr uint8_t kPlay = 0x10, kDown = 0x15;
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  return owner && At<uint8_t>(owner + kOwnerState) >= kPlay && At<uint8_t>(owner + kOwnerState) < kDown;
}
// PES's video thread (0x141B6C6F0) carries out what the game asks of a movie's player. It is not here and no movie is decoded, but a player asked to
// stop has to say so: before the owner loads a match it waits until every movie of sys::MovieManager is closed (0x14149D1D0).
constexpr uint64_t kMovieManager = 0x143704EA8, kMovieList = 8, kMovieOfNode = 0x10, kPlayerOfMovie = 0x18, kPlayerImpl = 0x10;
constexpr uint64_t kPlayerStatus = 0xEA, kPlayerRequests = 0xEC;
constexpr uint32_t kStopRequests = 0x207;  // the bits 0x141B6C7D9 tests
constexpr uint8_t kPlayerStopped = 0;

void StopMovies() {
  const uint64_t manager = At<uint64_t>(kMovieManager);
  if (!manager) return;
  const uint64_t end = At<uint64_t>(manager + kMovieList);
  for (uint64_t node = At<uint64_t>(end); node != end; node = At<uint64_t>(node)) {
    const uint64_t player = At<uint64_t>(At<uint64_t>(node + kMovieOfNode) + kPlayerOfMovie), impl = player ? At<uint64_t>(player + kPlayerImpl) : 0;
    if (!impl || !(At<uint32_t>(impl + kPlayerRequests) & kStopRequests)) continue;
    *reinterpret_cast<uint32_t*>(impl + kPlayerRequests) = 0;
    *reinterpret_cast<uint8_t*>(impl + kPlayerStatus) = kPlayerStopped;
  }
}

namespace {

// Every film PES plays in a match is a fox FixDemo player. Its button's method (slot 9, 0x141F18CC0: the bytes +0x54 and +0x56) ends the
// film at its next step if it may be skipped (+0x4B) and all is loaded. A player polls the pads itself (slot 13, 0x141F57440) unless it is
// deaf (+0x4E), which PES makes every film of a match in play: the walk-in and the ceremonies listen, a goal's, a foul's or a break's do
// not. So the order asks the poll's other questions, whether this film may be skipped now (slot 20, 0x141F59DC0) and, for a goal's film,
// whether its holder says no (+0x1B0, its object's +0x88), and presses. The replay has a button of its own, below.
// docs/re/pes-re-skip.md.
bool HeldBack(uint64_t player) {
  constexpr uint64_t kHolder = 0x1B0, kObjectOfHolder = 0x14041B640, kHolderAllows = 0x88, kFilms = 0x08, kFilmsEnd = 0x10;
  constexpr uint32_t kFirstGoalScene = 0x30001, kGoalScenes = 0x1B5;
  const uint64_t holder = At<uint64_t>(player + kHolder), object = holder ? CallPes(kObjectOfHolder, {holder}) : 0;
  return object && !At<uint8_t>(object + kHolderAllows) && At<uint64_t>(player + kFilms) != At<uint64_t>(player + kFilmsEnd) &&
         At<uint32_t>(At<uint64_t>(player + kFilms)) - kFirstGoalScene < kGoalScenes;
}

// Whether the player plays its film now; if it does and PES's conditions hold, its button is pressed.
bool PressSkip(uint64_t player) {
  constexpr uint64_t kPoll = 0x141F57440, kPollSlot = 13 * 8, kMaySlot = 20 * 8, kStep = 0x1D8, kPressed = 0x54, kByButton = 0x56;
  constexpr uint32_t kPlays = 6;
  if (!player) return false;
  const uint64_t table = At<uint64_t>(player);
  if (At<uint64_t>(table + kPollSlot) != kPoll || At<uint32_t>(player + kStep) != kPlays) return false;
  if (uint8_t(CallPes(At<uint64_t>(table + kMaySlot), {player, 1})) && !HeldBack(player)) {
    Store(player + kPressed, uint8_t{1});
    Store(player + kByButton, uint8_t{1});
  }
  return true;
}

}  // namespace

bool SkipScene(bool walk_in_only) {
  constexpr uint8_t kWalkIn = 0x0E, kWalkInRuns = 7;
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  if (!owner || At<uint8_t>(owner + kOwnerState) < kWalkIn) return false;
  const bool walk_in = At<uint8_t>(owner + kOwnerState) == kWalkIn;
  if (walk_in && At<uint8_t>(owner + kOwnerStep) < kWalkInRuns) return false;
  if (walk_in) return PressSkip(At<uint64_t>(owner + kOwnerEntrance));  // the button waits for the walk-in's film
  if (walk_in_only) return true;
  const uint64_t director = At<uint64_t>(kDirector), replay = At<uint64_t>(owner + kOwnerReplay);
  g_replay_skip = replay != 0;
  for (const uint64_t player : {director ? At<uint64_t>(director + kDirectorScene) : 0, At<uint64_t>(owner + kOwnerEntrance), At<uint64_t>(owner + kOwnerEnding)})
    PressSkip(player);
  return true;
}

// The same menu when the match and its replays are over. No period comes then: "continue" would show the end's scenes over and over; the match waits to be left.
bool WaitsAfterTheMatch() {
  constexpr uint32_t kFullTime = 10;
  return WaitsAtBreak() && At<uint32_t>(At<uint64_t>(At<uint64_t>(At<uint64_t>(kGameSlot) + kGameMatchInfo) + kInfoBlock) + kBlockHeader + kInfoPeriod) == kFullTime;
}

void PressContinue() {
  static int shown = 0;
  const bool asked = AskedContinue();
  const Highlights highlights = AskedHighlights();
  if (highlights == Highlights::kShow && WaitsAtBreak()) SendToMatch(kShowHighlights);
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  if ((highlights == Highlights::kNext || highlights == Highlights::kEnd) && owner && At<uint8_t>(owner + kOwnerState) == kReplay &&
      At<uint8_t>(owner + kOwnerReplayKind) == kHighlightsKind)
    Store(owner + kOwnerReplayEnds, highlights == Highlights::kNext ? kNextClip : kEndReplay);
  if (!WaitsAtBreak() || highlights != Highlights::kNone) shown = 0;
  else if (!WaitsAfterTheMatch() && (asked || (++shown >= kBreakShown_frames && !BreaksWait()))) {
    shown = 0;
    SendToMatch(kCloseBreakMenu);
  }
}

void TraceOwner() {  // every change of the owner's state and step, and of the match's load step
  constexpr uint64_t kMatchLoadStep = 0x08;  // match::Match, a u32: 0 to 0x1C it loads, 0x1D it plays (docs/ports/pes-port-MatchLife.md 2)
  static uint32_t last = ~0u;
  const uint64_t owner = At<uint64_t>(kMatchOwner), match = At<uint64_t>(kMatchSlot);
  const uint32_t now = uint32_t(owner ? At<uint16_t>(owner + kOwnerState) : 0xFFFF) << 16 | (match ? At<uint16_t>(match + kMatchLoadStep) : 0xFFFFu);
  if (now != last) std::fprintf(stderr, "pes_match: frame %d: owner %x step %x, match step %x\n", g_frame_number, now >> 16 & 0xFF, now >> 24, now & 0xFFFF);
  last = now;
}

void pes_fn_141F159F0(PesState& s);  // () -> who says whether a film may be skipped
void pes_fn_141F15A50(PesState& s);  // (that, the film's kind) -> whether it may
void pes_fn_1420B4010(PesState& s);  // (replay) -> whether nothing of it stands in the way
void pes_generated_1420B4180(PesState& s);

// (replay): PES asks every frame of a goal's replay whether it is to be ended, and reads button 8 of the pads to know (0x1420B41BA,
// 0x1420B4229). There are no pads here: the order "skip" is that button, under PES's two conditions, and its press leaves what PES's
// does (+0x4C, the pad +0x0D, +0x4F0). PES's caller ends the replay as ever.
void pes_fn_1420B4180(PesState& s) {
  constexpr int RAX = 0, RCX = 1, RDX = 2;
  constexpr uint64_t kKind = 0x14, kWhoPressed = 0x0D, kAsked = 0x4C, kWaiting = 0x4F0;
  const uint64_t replay = s.gpr[RCX], other = s.gpr[RDX];
  if (g_replay_skip && pes::Call<bool>(s, pes_fn_141F15A50, pes::Call<uint64_t>(s, pes_fn_141F159F0), pes::At<uint32_t>(replay + kKind)) &&
      pes::Call<bool>(s, pes_fn_1420B4010, replay)) {
    pes::At<uint8_t>(replay + kWhoPressed) = 0;
    pes::At<uint32_t>(replay + kAsked) = 1;
    pes::At<uint64_t>(replay + kWaiting) = 0;
    s.gpr[RAX] = 1;
    return;
  }
  s.gpr[RCX] = replay, s.gpr[RDX] = other;
  pes_generated_1420B4180(s);
}
