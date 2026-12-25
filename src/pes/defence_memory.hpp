// The defending team as PES's memory has it: what the adapters of defender_press, defender_tackle and keeper_save share. The rest of the match
// is in carrier_memory.hpp.
#pragma once
#include <cstddef>
#include <cstdint>

#include "carrier_memory.hpp"

namespace pes::defence {

using namespace pes::carrier;

inline constexpr uint32_t kNobody = 255;

// What a man is ordered to do or is doing; the numbers and names are PES's (table at 0x1434A4D50).
enum Order : int32_t {
  kNothing = 0x00, kFreeRun = 0x02, kWaitTimer = 0x11, kClear = 0x15, kSliding = 0x30, kTackle = 0x31, kCover = 0x32, kDelay = 0x33, kPress = 0x34, kSandwich = 0x35, kMark = 0x36, kDelayMark = 0x37,
  kBlock = 0x38, kContact = 0x39, kMatchUp = 0x3A, kGoalCover = 0x3C, kPassCourseCut = 0x3D, kKeeperPress = 0x3E,
  kKeeperCatches = 0x43
};
// The motion he is in (names at 0x1434A54D8, from 0x0D on).
enum Motion : int8_t {
  kMovesNot = 0x00, kLongPass = 0x08, kShortPass = 0x09, kShoots = 0x0A, kSlides = 0x0B, kSlidesAndKeeps = 0x0C, kTackles = 0x0D, kBlocks = 0x0E, kFallsDown = 0x11, kOvertaken = 0x14, kDodges = 0x15,
  kFallsInContact = 0x50, kTired = 0x52, kIsHurt = 0x57
};
inline bool IsOutOfIt(int8_t motion) { return motion == kFallsDown || motion == kOvertaken || motion == kFallsInContact || motion == kTired || motion == kIsHurt; }

// What a motion is (PES's table at 0x1426484F0).
inline bool Dribbles(int8_t motion) { return motion >= 0x04 && motion <= 0x06; }
inline bool Traps(int8_t motion) { return motion == 0x07; }
inline bool Kicks(int8_t motion) { return motion == kLongPass || motion == kShortPass || motion == kShoots; }
inline bool Slides(int8_t motion) { return motion == kSlides || motion == kSlidesAndKeeps; }
inline bool Staggers(int8_t motion) { return motion == 0x10 || motion == kFallsDown; }
inline bool IsAKeepersSave(int8_t motion) { return (motion >= 0x38 && motion <= 0x3D) || motion == 0x45; }

// The orders the owner of a team can give besides the tactics, at most four at once (docs/re/pes-re-tactics.md, 5).
enum Instruction : int { kGegenpress = 13, kTightMarking = 14, kCounterTarget = 15 };

// Where things lie in a team.
inline constexpr uint64_t kTeamGoesForTheBall = 0x78;    // his man at the ball, or first to reach it
inline constexpr uint64_t kTeamFacesTheCarrier = 0x7C;   // the last man with the order kMatchUp
inline constexpr uint64_t kTeamAttackHeading = 0x250, kTeamForward = 0x254, kTeamHasTheBall = 0x255;
inline constexpr uint64_t kTeamMarks = 0x558;            // whom each of them marks, 255 nobody
inline constexpr uint64_t kTeamOrders = 0xA2A0, kTeamOrderHistory = 0xA2CC, kOrderHistoryBytes = 0x34;
inline constexpr uint64_t kTeamOrderPlaces = 0x26C, kOrderPlaceBytes = 0x40;  // where the order sends him
inline constexpr uint64_t kTeamLines = 0x87D0, kLineBytes = 8;  // 0 defence, 1 midfield, 2 attack
inline constexpr uint64_t kTeamPositions = 0x4C00;       // 0 goalkeeper, 1 centre-back, ...
inline constexpr uint64_t kTeamSheet = 0x8E08;
inline constexpr uint64_t kTeamLevel = 0xA294, kTeamLevelIsOff = 0xA29C;  // the level times 100
inline constexpr uint64_t kTeamDefends = 0xA298;         // 3 the most aggressive
inline constexpr uint64_t kTeamAttackLevel = 0xB8A4;     // -1 all behind to 4 all forward
inline constexpr uint64_t kTeamChasesTheGame = 0xA53C, kTeamChasesFor = 0xA544;  // it is late and it is behind (0x140535650); frames since
inline constexpr int kMostAggressive = 3, kAllForward = 3, kHighestLevel = 6;

// Of the match and the ball.
inline constexpr uint64_t kMatchPlay = 0x116C, kMatchFrame = 0x1198, kMatchRestart = 0x1554, kMatchOnThePitch = 0x1748, kMatchKind = 0x1775;
inline constexpr int kInPlay = 1, kSetPiece = 3, kFreeKick = 5;
inline constexpr uint64_t kMainPads = 0x180;
inline constexpr uint64_t kAnalysisBall = 0x2482C;       // where the ball is, or will be met
inline constexpr uint64_t kAnalysisNearest = 0x22E4C, kNearestBytes = 200;  // both teams by their distance to a man
inline constexpr uint64_t kAnalysisOffsideLines = 0x40, kOffsideLineBytes = 0x14;
inline constexpr uint64_t kFieldHalfLength = 0x00, kFieldGoalAreaHalfWidth = 0x14, kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;  // 52.56, 9.16, 36.14, 20.12 m
inline constexpr uint64_t kMotionFacing = 0x554, kMotionAction = 0x5D0;

struct Nearest {  // one entry of the list
  uint32_t player;
  float distance_squared;
};

struct Distances {  // both teams by their distance to somebody or something
  Nearest of[2][kTeamSize];
  uint8_t count[2], rank[kPlayers];
  float Squared(uint32_t player) const { return IsPlayer(player) ? of[SideOf(player)][rank[player]].distance_squared : 0; }
};
static_assert(sizeof(Distances) == kNearestBytes);
inline constexpr uint64_t kAnalysisBallDistances = 0x2470C, kAnalysisBallTimes = 0x24840;  // to the ball; when each can be at it (INF)

struct Running {  // the motion of a man
  uint8_t unknown_00;
  Motion motion;
  uint8_t unknown_02[6];
  uint32_t flags;
  uint8_t unknown_0C[0x0E];
  uint16_t frame, contact_frame;
};
static_assert(offsetof(Running, flags) == 0x08 && offsetof(Running, frame) == 0x1A && offsetof(Running, contact_frame) == 0x1C);

inline uint32_t NumberOf(uint32_t player) { return player < kPlayers ? player % kTeamSize : 0; }
inline int Opposite(int side) { return side == 0; }
inline bool IsOnThePitch(uint32_t player) { return At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kMatchOnThePitch + player) != 0; }

}  // namespace pes::defence
