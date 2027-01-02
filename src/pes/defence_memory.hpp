// The defending team as PES's memory has it: what the adapters of defender_press, defender_tackle and keeper_save share. The rest of the match
// is in carrier_memory.hpp.
#pragma once
#include <cstddef>
#include <cstdint>

#include "carrier_memory.hpp"
#include "pes_names.hpp"

namespace pes::defence {

using namespace pes::carrier;

inline constexpr uint32_t kNobody = 255;

// What a motion is (PES's table at 0x1426484F0).
inline bool Dribbles(int8_t motion) { return motion >= 0x04 && motion <= 0x06; }
inline bool Traps(int8_t motion) { return motion == 0x07; }
inline bool Kicks(int8_t motion) { return motion == kLongPass || motion == kShortPass || motion == kShoots; }
inline bool Slides(int8_t motion) { return motion == kSlides || motion == kSlidesAndKeeps; }
inline bool Staggers(int8_t motion) { return motion == 0x10 || motion == kFallsDown; }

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
inline constexpr uint64_t kTeamPositions = 0x4C00;       // each man's role, role.hpp; not the 13 positions of the line-up
inline constexpr uint64_t kTeamSheet = 0x8E08;
inline constexpr uint64_t kTeamLevel = 0xA294, kTeamLevelIsOff = 0xA29C;  // the level times 100
inline constexpr uint64_t kTeamDefends = 0xA298;         // 3 the most aggressive
inline constexpr uint64_t kTeamAttackLevel = 0xB8A4;     // -1 all behind to 4 all forward
inline constexpr uint64_t kTeamChasesTheGame = 0xA53C, kTeamChasesFor = 0xA544;  // it is late and it is behind (0x140535650); frames since
inline constexpr int kMostAggressive = 3, kAllForward = 3, kHighestLevel = 6;

// Of the match and the ball.
inline constexpr uint64_t kMatchPlay = 0x116C, kMatchFrame = 0x1198, kMatchRestart = 0x1554, kMatchOnThePitch = 0x1748, kMatchKind = 0x1775;
inline constexpr uint64_t kMatchPeriod = 0x1168, kMatchPlayedFrames = 0x119C;
inline constexpr int kInPlay = 1, kStopped = 2, kSetPiece = 3, kFreeKick = 5;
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
inline bool IsOnThePitch(uint32_t player) { return (uint32_t(player) <= 21 && At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kMatchOnThePitch + player) != 0); }

}  // namespace pes::defence
