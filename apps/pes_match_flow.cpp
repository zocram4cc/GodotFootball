#include "pes_match_flow.hpp"

#include <cstdio>
#include <functional>
#include <utility>

#include "pes_match_addresses.hpp"
#include "pes_match_answers.hpp"
#include "pes_match_coach.hpp"
#include "pes_match_real.hpp"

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
// The pause's Replay (docs/re/pes-re-match-replay.md). PES's menu sends the owner kReplayOfPlay (0x1404D75D0); the owner plays the frames its
// recorder keeps and, once they are ended, sends the match on by itself (0x141FDB4A9).
constexpr uint32_t kReplayOfPlay = 0x105000A, kStopPlay = 0x1050004, kResumePlay = 0x1050003;
constexpr uint8_t kPlayState = 0x10, kPauseReplayKind = 0;
constexpr uint64_t kScreens = 0x1437F5CA8, kFadesOfScreen = 0x18;

bool g_skip_pressed = false;  // the skip button is down for the scene of the match that plays, until the driver below has read it

}  // namespace

bool InBreak() {
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  return owner && At<uint8_t>(owner + kOwnerState) == kBreak;
}

bool WaitsAtBreak() { return InBreak() && At<uint8_t>(At<uint64_t>(kMatchOwner) + kOwnerStep) == kBreakWaits; }

Fades ScreenFades() {
  constexpr size_t kKinds = 5;
  Fades fades{};
  if (const uint64_t screens = At<uint64_t>(kScreens))
    for (size_t i = 0; i < fades.size(); ++i) fades[i] = At<uint64_t>(At<uint64_t>(screens + i / kKinds * 8) + kFadesOfScreen + i % kKinds * 8);
  return fades;
}

namespace {

// The replay fades the match's screen out when it ends (0x1420B33B0) and leaves it so for whoever comes next to fade it in. After a goal that is the
// next scene's film; after the pause's replay it is PES's menu, which is not here: 0x141F15F00's work, with the half second the owner gives the fade
// in at a break (0x141FBF3DA; INF for the menu). Left out, a later scene of the match runs a frame longer than it would.
void FadeMatchScreenIn() {
  constexpr uint64_t kMatchScreen = 1, kKindShown = 0x04, kFadeInSlot = 3 * 8, kHalfSecond = 0x142565600;
  const uint64_t screens = At<uint64_t>(kScreens);
  if (!screens) return;
  const uint64_t screen = At<uint64_t>(screens + kMatchScreen * 8), fade = At<uint64_t>(screen + kFadesOfScreen + At<uint32_t>(screen + kKindShown) * 8);
  if (At<int32_t>(fade + kFadeState) == kFadeKeeps) Run({At<uint64_t>(At<uint64_t>(fade) + kFadeInSlot), fade, g_capture.gpr[RDX], At<float>(kHalfSecond)});
}

}  // namespace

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
}

void RunFrame(const Call& frame) {
  WithFades([&] { BesideReal() ? RunFrameBesideReal(frame) : Run(frame); });
}

// From the kick-off's state to the last one before a match is taken down (0x15): there its owner takes kLeaveMatch.
bool MatchRuns() {
  constexpr uint8_t kDown = 0x15;
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  return owner && At<uint8_t>(owner + kOwnerState) >= kPlayState && At<uint8_t>(owner + kOwnerState) < kDown;
}

bool InPauseReplay() {
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  return owner && At<uint8_t>(owner + kOwnerState) == kReplay && At<uint8_t>(owner + kOwnerReplayKind) == kPauseReplayKind;
}

// PES's pause has stopped the match when its Replay is chosen; ours only stops asking for frames, so the match is stopped here first. Stopped in the
// frame the replay is asked, the ball runs a frame more than the men, and the match goes on otherwise than it would have.
void PlayReplay() {
  static bool stopped = false, shown = false;
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  const uint8_t state = owner ? At<uint8_t>(owner + kOwnerState) : 0;
  const bool replays = InPauseReplay();
  if (std::exchange(shown, replays) && !replays) FadeMatchScreenIn();
  if (std::exchange(stopped, false)) SendToMatch(state == kPlayState ? kReplayOfPlay : kResumePlay);
  else if (AskedReplay() && state == kPlayState) stopped = true, SendToMatch(kStopPlay);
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

// Three kinds of scene, each with a skip button of its own (docs/re/pes-re-skip.md). There are no pads here: the order "skip" is the press.
// 1. The walk-in's and the end's film, fox FixDemo players of the owner's, look for it themselves while they play (step 6), in vtable slot 13
//    (0x141F57440): no for a player that does not listen (+0x4E), no unless slot 20 (0x141F59DC0) says this film may be skipped now, no for a
//    goal's scene whose holder says so (+0x1B0, its object's +0x88), and then the pads' button 8. The order goes through the same conditions
//    and does what the press does (slot 9, 0x141F18CC0: the bytes +0x54 and +0x56).
// 2. The director's films (goals, cards, substitutions, breaks) do not listen. His driver asks the pads' orders: __wrap_match_driver.
// 3. A replay keeps the mark that it is to end (+0x11): 0x1420B4180 answers by it whether the button was pressed, and 0x1420B4460 looks at it
//    before every clip. Whether this replay may be ended now, 0x1420B4180 asks first.
bool HeldBack(uint64_t player) {
  constexpr uint64_t kHolder = 0x1B0, kObjectOfHolder = 0x14041B640, kHolderAllows = 0x88, kFilms = 0x08, kFilmsEnd = 0x10;
  constexpr uint32_t kFirstGoalScene = 0x30001, kGoalScenes = 0x1B5;
  const uint64_t holder = At<uint64_t>(player + kHolder), object = holder ? CallPes(kObjectOfHolder, {holder}) : 0;
  return object && !At<uint8_t>(object + kHolderAllows) && At<uint64_t>(player + kFilms) != At<uint64_t>(player + kFilmsEnd) &&
         At<uint32_t>(At<uint64_t>(player + kFilms)) - kFirstGoalScene < kGoalScenes;
}

// Whether the player looks for its button now; if it does and PES's conditions hold, it is pressed.
bool PressSkip(uint64_t player) {
  constexpr uint64_t kPoll = 0x141F57440, kPollSlot = 13 * 8, kMaySlot = 20 * 8, kStep = 0x1D8, kDeaf = 0x4E, kPressed = 0x54, kByButton = 0x56;
  constexpr uint32_t kPlays = 6;
  if (!player) return false;
  const uint64_t table = At<uint64_t>(player);
  if (At<uint64_t>(table + kPollSlot) != kPoll || At<uint32_t>(player + kStep) != kPlays) return false;
  if (!At<uint8_t>(player + kDeaf) && uint8_t(CallPes(At<uint64_t>(table + kMaySlot), {player, 1})) && !HeldBack(player)) {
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
  constexpr uint64_t kReplayToEnd = 0x11;
  const uint64_t replay = At<uint64_t>(owner + kOwnerReplay);
  const bool highlights = At<uint8_t>(owner + kOwnerReplayKind) == kHighlightsKind;  // they have orders of their own
  if (At<uint8_t>(owner + kOwnerState) != kReplay) g_skip_pressed = true;
  else if (replay && !highlights) Store(replay + kReplayToEnd, uint8_t{1});
  for (const uint64_t player : {At<uint64_t>(owner + kOwnerEntrance), At<uint64_t>(owner + kOwnerEnding)}) PressSkip(player);
  return true;
}

// 0x140445E90(director, ...) drives what stands between two spells of play, once a frame. It asks the order at +0x30 of every pad
// (registry::CommandInfo), whether that pad may skip now (0x14047D660), and hands the answer down to the phase that plays (0x14047C2D0), which
// ends the film, or drops it while it still loads. PES looks only whether an order stands there, not which. Without a scene there is nothing to
// skip, and the press is dropped.
extern "C++" {
void __real_match_driver(PesState& s) __asm__("__real__Z16pes_fn_140445E90R8PesState");
void __wrap_match_driver(PesState& s) __asm__("__wrap__Z16pes_fn_140445E90R8PesState");
}
void __wrap_match_driver(PesState& s) {
  constexpr uint64_t kContext = 0x17860, kContextCommands = 0x68, kSkipOrder = 0x30;  // the first pad's record
  constexpr uint8_t kAnyOrder = 1;
  const uint64_t director = s.gpr[RCX];
  if (!std::exchange(g_skip_pressed, false) || !At<uint64_t>(director + kDirectorScene)) return __real_match_driver(s);
  const uint64_t order = At<uint64_t>(At<uint64_t>(At<uint64_t>(director + kContext)) + kContextCommands) + kSkipOrder;
  const uint8_t before = At<uint8_t>(order);
  Store(order, kAnyOrder);
  __real_match_driver(s);
  Store(order, before);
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
  else if (!WaitsAfterTheMatch() && (asked || (++shown >= kBreakShown_frames && !BreaksWait() && !BesideReal()))) {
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
