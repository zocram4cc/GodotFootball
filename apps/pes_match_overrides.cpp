// Functions of PES's that this program answers itself, because what they ask (the renderer, the sound middleware, the clock, the
// stadium packs) is not here or is done another way.
#include <algorithm>
#include <utility>
#include <cstring>
#include <iterator>

#include "pes_match_camera.hpp"
#include "pes_match_addresses.hpp"
#include "pes_match_process.hpp"
#include "pes_match_real.hpp"
#include "pes_match_system.hpp"
#include "pes_match_teams.hpp"
#include "../src/pes/pes_call.hpp"

// The linker sends the layer's calls of these here (CMakeLists.txt: --wrap).
extern "C++" {
void __real_pose(PesState& s) __asm__("__real__Z16pes_fn_14195D010R8PesState");
void __real_pose_now(PesState& s) __asm__("__real__Z16pes_fn_14195D080R8PesState");
void __wrap_pose_now(PesState& s) __asm__("__wrap__Z16pes_fn_14195D080R8PesState");
void __wrap_pose(PesState& s) __asm__("__wrap__Z16pes_fn_14195D010R8PesState");
void __real_anime(PesState& s) __asm__("__real__Z27pes_service_anime_singletonR8PesState");
void __wrap_anime(PesState& s) __asm__("__wrap__Z27pes_service_anime_singletonR8PesState");
}

namespace {

// Lets PES hand out the next buffer of a ring of poses at once.
void ReleasePose(PesState& s) {
  constexpr uint64_t kRing = 0x08, kBuffers = 0x08, kBuffersEnd = 0x10, kNextBuffer = 0x20, kReaders = 0x2C;
  const uint64_t ring = s.rd(s.gpr[RCX] + kRing, 8), first = s.rd(ring + kBuffers, 8);
  if (first != s.rd(ring + kBuffersEnd, 8)) s.wr(s.rd(first + 8 * s.rd(ring + kNextBuffer, 4), 8) + kReaders, 0, 4);
}

}  // namespace

// sys::PreReadStadium takes another stadium (this, number): PES gives back the old stadium's pack to CRI's file system and opens the new one's. Here the
// files of every stadium's pack are at hand from the start (PesVfs), so only the number is left to do. 0x45: PES's own exception.
void pes_fn_1414A8420(PesState& s) {
  constexpr uint32_t kKeeps = 0x45;
  if (const uint32_t stadium = uint32_t(s.gpr[RDX]); stadium != kKeeps) s.wr(s.gpr[RCX] + kStadiumId, stadium, 4);
}

// Both hand out the next buffer of a ring of poses, but only when the renderer has read it (its reader count at +0x2C is 0): 0x14195D010 waits
// for that (the bodies), 0x14195D080 goes without (hands and faces). Godot reads a copy, so the count is taken to 0 first.
void __wrap_pose(PesState& s) {
  ReleasePose(s);
  __real_pose(s);
}
void __wrap_pose_now(PesState& s) {
  ReleasePose(s);
  __real_pose_now(s);
}
// Functions whose body the packer hides behind a check outside PES's image. That check is not run: what the function does is written out here. The
// library's functions are weak symbols, so these stand in for them everywhere.
// 0x14195C270 copies two arrays into a packet for PES's renderer and returns. The renderer is not here and its allocator answers "no memory"
// (tools/dev/translate/stubs.json, 141957C50), which PES does not expect in this place: it writes into the packet all the same.
void pes_fn_14195C270(PesState& s) {}
// 0x141978560 asks the renderer's scene whether it still draws parts of a stadium. PES waits for a "no" before it loads another match's; the parts leave
// the scene in a step of the renderer's, which is not here, long after the loader (0x141E8B390) gave them up.
void pes_fn_141978560(PesState& s) { s.gpr[RAX] = 0; }
// 0x141AE8590, asked in the same place: are the eight lists of cobra::And::AnimManager empty? Two hold the one entry they had when the state was captured,
// and nobody here takes it out (which step of PES's does is open).
void pes_fn_141AE8590(PesState& s) { s.gpr[RAX] = 1; }
// 0x141489930 hands the middleware the ears, the camera's place and direction, once a frame (0x14143BDB0). Godot has its own.
void pes_fn_141489930(PesState& s) {}
// PES's clock, in ticks of 0.1 us (0x141B34AD0 makes milliseconds of them): the time of the match's frames, so that a run repeats. Its timers wait by
// it, the crowd's cheer 250 ms after a goal among them.
constexpr uint64_t kClockTicksPerS = 10'000'000, kClockFramesPerS = 60;
uint64_t ClockTicks(int frame) { return uint64_t(frame) * kClockTicksPerS / kClockFramesPerS; }
void pes_fn_141B34A30(PesState& s) {
  const uint64_t real = BesideReal() ? RealClock(g_frame_number) : 0;
  s.gpr[RAX] = real ? real : ClockTicks(g_frame_number);
}
// The match's random numbers start from the clock's milliseconds in these calls, so in PES no two matches are the same: the match's own (0x140441FC0,
// 0x1404357E0, 0x140504100, 0x14051E400), every player's (0x1406EB670; his kicks scatter by it) and the program's (0x1415870F0). Here the seed is added
// to the time of the match's frames: the computer's clock or the one asked for, and one more for each further match of a run (NextSeed).
// A later match of a run is to get the random numbers it would get if played first, so these calls get the time the first match got here at.
constexpr uint64_t kSeedReturns[] = {0x14043581A, 0x1404422A7, 0x140504311, 0x14051E501, 0x1406EBAC9, 0x14158713C};
void pes_generated_141B34AD0(PesState& s);
void pes_fn_141B34AD0(PesState& s) {
  if (BesideReal() || std::ranges::find(kSeedReturns, At<uint64_t>(s.gpr[RSP])) == std::end(kSeedReturns)) return pes_generated_141B34AD0(s);
  static int first = 0, ahead = 0;  // the frame of the first match's first such call, and how many frames later than that this match's came
  if (std::exchange(g_match_is_new, false)) {
    if (!first) first = g_frame_number;
    ahead = g_frame_number - first;
  }
  s.gpr[RCX] -= ClockTicks(g_frame_number) - ClockTicks(g_frame_number - ahead);  // the ticks to be made milliseconds
  pes_generated_141B34AD0(s);
  s.gpr[RAX] += g_seed;
}
// The layer's service stands for 0x141AEB7C0, which makes the animation's own system, and with it fox::ph::Daemon, the physics' one, where there is none
// (0x141AEACBE). The service leaves that out: a match that was taken down whole took it along, and the next one's nets and flags ask for it.
// The animation's system then says which bodies may touch (its record +0x28, 0x141AEB0E2) and has touching bodies share an island (0x141AEAFDB). With
// the physics' own rule everything touches everything: that filled the physics' memory within minutes, no body moved any more, and players whose
// ragdoll was on were drawn metres away from where they were.
void __wrap_anime(PesState& s) {
  constexpr uint64_t kAnimation = 0x1437CEA40, kPhysics = 0x1437785B0, kMakePhysics = 0x141861380, kStartPhysics = 0x1418631E0, kSwitches = 0xA8;
  constexpr uint64_t kSystem = 0x38, kWorld = 0x48, kWorldFlags = 0x344, kWhoTouches = 0x28, kSetWhoTouches = 0x1418791D0;
  constexpr uint32_t kIslands = 2;
  __real_anime(s);
  if (At<uint64_t>(kPhysics)) return;
  const uint64_t made = s.gpr[RAX];
  CallBack(s, kMakePhysics, 0, 0);
  s.wr(At<uint64_t>(kPhysics) + kSwitches, 0x101, 2);
  CallBack(s, kStartPhysics, At<uint64_t>(kPhysics), 0);
  const uint64_t system = At<uint64_t>(At<uint64_t>(kPhysics) + kSystem), flags = At<uint64_t>(system + kWorld) + kWorldFlags;
  s.wr(flags, At<uint32_t>(flags) | kIslands, 4);
  CallBack(s, kSetWhoTouches, system, At<uint64_t>(At<uint64_t>(kAnimation) + kWhoTouches));
  s.gpr[RAX] = made;
}
// 0x141481FD0: is the sound still busy loading a match's banks? The match's owner waits for it (its state 0xD). The banks are the sound middleware's, which
// does not run here: Godot plays the sounds, and nobody would ever say they are there.
void pes_fn_141481FD0(PesState& s) { s.gpr[RAX] = 0; }

// 0x1408CB0B0(a man's record, a playing style, his position's class): has he the style, and does it work there? PES asks a table for the second,
// 0x142613D20, ten words of bits, goalkeeper first. The 4chan Cup's ALLSTYLEPES2021.exe has kAllStyles in all ten, which is this without the table;
// the table itself is part of the translated function, so changing it in PES's memory does nothing.
extern "C++" {
void __real_style_counts(PesState& s) __asm__("__real__Z16pes_fn_1408CB0B0R8PesState");
void __wrap_style_counts(PesState& s) __asm__("__wrap__Z16pes_fn_1408CB0B0R8PesState");
}
void __wrap_style_counts(PesState& s) {
  constexpr uint64_t kStyles = 0x48;
  constexpr uint32_t kAllStyles = 0x1FFFFF, kShiftBits = 31;
  if (!AllStylesCount()) return __real_style_counts(s);
  const uint32_t his = uint32_t(s.rd(s.gpr[RCX] + kStyles, 4)) & kAllStyles;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | (his >> (s.gpr[RDX] & kShiftBits) & 1);
}

// 0x140A424E0(team, level times 100, side): the level a side plays at. PES has the match level for a side of the computer's, but Super Star for any side
// with a controller, and in our matches both have a coach's (0x141FBA473, 0x141FCF3E3): the row "Match Level" changed nothing. Here it counts for both.
// At Super Star the match is PES's own.
extern "C++" {
void __real_side_level(PesState& s) __asm__("__real__Z16pes_fn_140A424E0R8PesState");
void __wrap_side_level(PesState& s) __asm__("__wrap__Z16pes_fn_140A424E0R8PesState");
}
void __wrap_side_level(PesState& s) {
  if (BesideReal()) return __real_side_level(s);
  constexpr uint32_t kOneLevel = 100;
  s.gpr[RDX] = MatchLevel() * kOneLevel;
  __real_side_level(s);
}

// 0x14092AF10(a man's body, his record): what his condition of the day makes of his abilities, each frame. A Legend team's men all get the best condition,
// and those of a lower team that plays against one a worse one. With PES's Super Star for coached sides neither ever happened to them; here each man keeps
// his own condition at Legend too (owner, 31-12-26), so the two teams are Super Star while PES works it out.
extern "C++" {
void __real_condition(PesState& s) __asm__("__real__Z16pes_fn_14092AF10R8PesState");
void __wrap_condition(PesState& s) __asm__("__wrap__Z16pes_fn_14092AF10R8PesState");
void pes_fn_140A48A30(PesState& s);  // (the match, side) -> the team
}
void __wrap_condition(PesState& s) {
  constexpr uint32_t kLegend = 6, kSuperStarTimes100 = 500;
  constexpr uint64_t kTeamLevel = 0xA294;
  if (BesideReal() || MatchLevel() != kLegend) return __real_condition(s);
  uint64_t gpr[std::size(s.gpr)];
  std::copy(std::begin(s.gpr), std::end(s.gpr), gpr);
  uint32_t* level[2];
  uint32_t was[2];
  for (int side = 0; side < 2; ++side) {
    level[side] = &pes::At<uint32_t>(pes::Call<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kGameSlot), side) + kTeamLevel);
    was[side] = std::exchange(*level[side], kSuperStarTimes100);
  }
  std::copy(std::begin(gpr), std::end(gpr), s.gpr);
  __real_condition(s);
  for (int side = 0; side < 2; ++side) *level[side] = was[side];
}

// Two tables of PES's that its limits on a formation keep it inside (0x141FC1590), and that freehand's formations leave.

// 0x14150EE70(eleven men: number and more, the position at +8; 16 bytes each): sorts them for the line-up's graphic into goalkeeper, defenders,
// midfielders and forwards, six places each, and answers which of its 27 graphics shows such a formation, 27 for none. With more than six of one kind
// the places run over into the next, and past the last into the frame of the function (ten forwards: a wild pointer in the line-up, 0x1420D9A90).
// Then: no graphic of its own, and the men stay in their order.
extern "C++" {
void __real_line_up_rows(PesState& s) __asm__("__real__Z16pes_fn_14150EE70R8PesState");
void __wrap_line_up_rows(PesState& s) __asm__("__wrap__Z16pes_fn_14150EE70R8PesState");
}
void __wrap_line_up_rows(PesState& s) {
  constexpr uint64_t kMen = 11, kStride = 0x10, kPosition = 0x08;
  constexpr uint32_t kPlaces = 6, kNoGraphic = 27, kLastOfKind[] = {0, 3, 8, 12};  // GK; CB to RB; DMF to AMF; LWF to CF
  uint32_t of_kind[std::size(kLastOfKind)] = {};
  for (uint64_t man = 0; man < kMen; ++man) {
    const uint32_t position = At<uint32_t>(s.gpr[RCX] + kStride * man + kPosition);
    size_t kind = 0;
    while (kind + 1 < std::size(kLastOfKind) && position > kLastOfKind[kind]) ++kind;
    if (++of_kind[kind] > kPlaces) {
      s.gpr[RAX] = kNoGraphic;
      return;
    }
  }
  __real_line_up_rows(s);
}

// 0x140A40CA0(a team, out: a count and eleven men, the side, by class or by position): the side's men in the order of their classes, those of one
// class in the order PES's table gives for that many. The table goes to ten; with all eleven in one (ten forwards in front of a goalkeeper who is one
// too) PES reads past it, and the translated code stops there. Then: the men in the order of the squad.
extern "C++" {
void __real_men_by_class(PesState& s) __asm__("__real__Z16pes_fn_140A40CA0R8PesState");
void __wrap_men_by_class(PesState& s) __asm__("__wrap__Z16pes_fn_140A40CA0R8PesState");
}
void __wrap_men_by_class(PesState& s) {
  constexpr uint64_t kClasses = 0x3FB8;  // a word a man
  constexpr uint32_t kMen = 11;
  const uint64_t team = s.gpr[RCX], out = s.gpr[RDX];
  const uint32_t side = uint32_t(s.gpr[R8]);
  const bool by_class = (s.gpr[R9] & 0xFF) != 0;
  // Its own reading of the word (0x140A40D40): 1 and 2 are one class, 3 and 4, 5 and 6, 7 to 9; all else is the first.
  const auto kind = [&](uint32_t man) {
    const uint32_t word = At<uint32_t>(team + kClasses + 4 * man);
    return !by_class ? word : word == 0 || word > 9 ? 0 : word < 3 ? 1 : word < 5 ? 3 : word < 7 ? 6 : 9;
  };
  for (uint32_t man = 1; man < kMen; ++man)
    if (kind(man) != kind(0)) return __real_men_by_class(s);
  Store(out, kMen);
  for (uint32_t man = 0; man < kMen; ++man) Store(out + 4 + 4 * man, side * kMen + man);
  s.gpr[RAX] = out;
}

// 0x1408C48C0(a man's reckoning; his body at +0x7D8): among other things reads the list of what his body has touched (+0x3AA0 of the body: head at
// +0x20, count at +0x28; the next of a node at +0x10). Its nodes come from a pool that PES hands out anew at each of its physics steps, and the list
// is emptied by that step (0x141B97700). With both teams all goalkeepers a man's list is never emptied: it takes a node it already has, becomes a
// ring, and the reading (0x1408C31C0) does not end (seen: frame 8,617, the man 21, 34 entries, no emptying). Such a ring is emptied as PES empties
// the list.
extern "C++" {
void __real_read_touches(PesState& s) __asm__("__real__Z16pes_fn_1408C48C0R8PesState");
void __wrap_read_touches(PesState& s) __asm__("__wrap__Z16pes_fn_1408C48C0R8PesState");
}
void __wrap_read_touches(PesState& s) {
  constexpr uint64_t kBody = 0x7D8, kTouches = 0x3AA0, kHead = 0x20, kCount = 0x28, kNext = 0x10;
  constexpr uint32_t kPoolNodes = 400;  // 0x141B985F9: no list is longer than the pool
  const uint64_t body = At<uint64_t>(s.gpr[RCX] + kBody), touches = body ? At<uint64_t>(body + kTouches) : 0;
  if (touches) {
    uint64_t node = At<uint64_t>(touches + kHead);
    for (uint32_t n = 0; node && n < kPoolNodes; ++n) node = At<uint64_t>(node + kNext);
    if (node) Store(touches + kHead, uint64_t{0}), Store(touches + kCount, uint32_t{0});
  }
  __real_read_touches(s);
}

namespace {
pes::MatchStands g_stands;
}
const pes::MatchStands& Stands() { return g_stands; }

// 0x141E9D2F0(the stadium's drawing, what to leave out): with every camera, also a scene's and the replay's. A word of 0 leaves its part as it was; kSet
// alone says "nothing".
extern "C++" {
void __real_stands(PesState& s) __asm__("__real__Z16pes_fn_141E9D2F0R8PesState");
void __wrap_stands(PesState& s) __asm__("__wrap__Z16pes_fn_141E9D2F0R8PesState");
}
void __wrap_stands(PesState& s) {
  constexpr uint64_t kTiers = 0x00, kBoardFace = 0x0C, kBoardBack = 0x10, kShadows = 0x14, kSceneParts = 0x34;
  constexpr uint32_t kSet = 0x0F000000;
  const uint64_t asked = s.gpr[RDX];
  const auto take = [asked](uint64_t at, uint32_t& kept) {
    if (const uint32_t sides = At<uint32_t>(asked + at)) kept = sides & ~kSet;
  };
  for (uint64_t tier = 0; tier < std::size(g_stands.tier); ++tier) take(kTiers + tier * sizeof(uint32_t), g_stands.tier[tier]);
  take(kBoardFace, g_stands.board_face), take(kBoardBack, g_stands.board_back);
  g_stands.no_shadow = (At<uint32_t>(asked + kShadows) & ~kSet) != 0;
  if (const uint32_t scene = At<uint32_t>(asked + kSceneParts)) g_stands.in_scenes = (scene & ~kSet) == 0;
  __real_stands(s);
}

// The match's orders to the stadium's screens, on their way to its drawing side: what a screen is to show (0x141EAD690: screen, mode), with every change of
// view (0x141E9DC70), and the score (0x141EAD610: home, away; from 0x140453AB0).
namespace {
pes::MatchScreens g_screens;
}
const pes::MatchScreens& Screens() { return g_screens; }

extern "C++" {
void __real_screen_mode(PesState& s) __asm__("__real__Z16pes_fn_141EAD690R8PesState");
void __wrap_screen_mode(PesState& s) __asm__("__wrap__Z16pes_fn_141EAD690R8PesState");
void __real_screen_score(PesState& s) __asm__("__real__Z16pes_fn_141EAD610R8PesState");
void __wrap_screen_score(PesState& s) __asm__("__wrap__Z16pes_fn_141EAD610R8PesState");
}
void __wrap_screen_mode(PesState& s) {
  const uint32_t screen = uint32_t(s.gpr[RCX]), mode = uint32_t(s.gpr[RDX]);
  // The stadium's drawing passes on no order for screens 1 and 3 (0x1419B0B8A), and the screens take modes below 8 (0x1419ECB70).
  if (screen < pes::MatchScreens::kScreens && ((screen - 1) & ~2u) != 0 && mode < 8) g_screens.mode[screen] = pes::MatchScreens::Mode(mode);
  __real_screen_mode(s);
}
void __wrap_screen_score(PesState& s) {
  constexpr uint32_t kMostShown = 99;
  g_screens.goals[0] = uint8_t(std::min(uint32_t(s.gpr[RCX]), kMostShown));
  g_screens.goals[1] = uint8_t(std::min(uint32_t(s.gpr[RDX]), kMostShown));
  __real_screen_score(s);
}

namespace {
bool g_scene_exposure = false;
}
bool SceneExposure() { return g_scene_exposure; }

// 0x1419C9320(which): the order to the renderer that sets the rig's exposure in force, 0 the one for play and 1 the one for scenes. 0x141E9DC70 gives it with
// every change of view; the men waiting for the kick-off still have the scenes'.
extern "C++" {
void __real_exposure(PesState& s) __asm__("__real__Z16pes_fn_1419C9320R8PesState");
void __wrap_exposure(PesState& s) __asm__("__wrap__Z16pes_fn_1419C9320R8PesState");
}
void __wrap_exposure(PesState& s) {
  g_scene_exposure = uint32_t(s.gpr[RCX]) != 0;
  __real_exposure(s);
}
