// The shape of a team as PES draws it, in its memory: what the adapters of team_lines, line_width, line_places and attack_places share. PES draws one
// team for one of two phases a logic frame, with and without the ball by turns (0x1405EC600), and hands these structs from step to step.
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "ball_flight/pes_memory.hpp"
#include "pes_call.hpp"

void pes_fn_140A62180(PesState& s);
void pes_fn_140A63950(PesState& s);

namespace pes::shape {

using ball_flight::Vec3;

inline constexpr uint64_t kMatchMain = 0x1436F3DC8;
inline constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize;
enum Line { kDefenders = 0, kMidfielders = 1, kForwards = 2, kLines = 3 };

// The pitch in PES's memory, metres from its middle: along it, and across where the name says so.
inline constexpr uint64_t kPitchGoalLine = 0x00, kPitchTouchLine = 0x04, kPitchGoalArea = 0x10, kPitchGoalAreaAcross = 0x14, kPitchBox = 0x18, kPitchBoxAcross = 0x1C,
                          kPitchPenaltySpot = 0x20, kPitchCircle = 0x44;

inline constexpr uint64_t kMatchPlay = 0x116C, kMatchFrame = 0x1198, kMatchRestartStep = 0x11D4, kMatchFreeKickKind = 0x14BC, kMatchGoalKickKind = 0x14C4,
                          kMatchRestart = 0x1554, kMatchRestartSide = 0x1558, kMatchSpot = 0x155C, kMatchOnPitch = 0x1748;
inline constexpr int kInPlay = 1, kShort = 1;

// Of the analysis of both teams; the lines are world places, 0x14 bytes a side.
inline constexpr uint64_t kRearmostMen = 0x38, kDefenceLines = 0x40, kOffsideLines = 0x44, kLinesBytes = 0x14;  // INF, the first two
inline constexpr uint64_t kSeenBall = 0x2482C, kNextMan = 0x2483C;

inline constexpr uint64_t kTeamChaser = 0x78, kTeamTrapLine = 0x13C, kTeamTrap = 0x140, kTeamDirection = 0x254, kTeamPlaces = 0x4B4C, kTeamBackLine = 0x875C,
                          kTeamBackLineWithTheBall = 0x8798, kTeamLineOfMan = 0x87D0, kTeamSheet = 0x8E08, kTeamActions = 0xA2A0, kTeamComLevel = 0xA294,
                          kTeamRaisesLine = 0xA298, kTeamNoComLevel = 0xA29C, kTeamChases = 0xA53C, kTeamChasesSince = 0xA540, kTeamPresser = 0xA56C,
                          kTeamEverybodyBack = 0xB8A3, kTeamAttackLevel = 0xB8A4, kTeamFreeKickPlan = 0xB8B4;

// The numbers and switches of the team sheet, and the instructions, by PES's numbers (docs/re/pes-re-tactics.md 1, 2, 6).
enum SheetNumber { kSupportRange = 0, kDefensiveLine = 2, kCompactness = 3 };
enum SheetSwitch { kBuildUp = 1, kDefensiveStyle = 4 };
// The coach's instructions by PES's numbers (docs/re/pes-re-tactics.md 6.2, names INF). kDefensive is given to one man, the others to a side.
enum Instruction {
  kHugTheTouchline = 1, kFalseFullBacks = 3, kAttackingFullBacks = 4, kWingRotation = 5, kTikiTaka = 6, kCentringTargets = 7, kDefensive = 8,
  kSwarmTheBox = 11, kDeepDefensiveLine = 12, kGegenpress = 13, kCounterTarget = 15
};
inline constexpr uint32_t kWholeTeam = 0xFF;

// How far a line of the formation reaches as the coach drew it (0x1405FA7C0); across in the team's own frame.
struct Reach {
  float front, rear, left, right;
  float to_the_forwards;  // metres from its front to theirs
};
static_assert(sizeof(Reach) == 0x14);
struct Drawn {
  Reach line[kLines], whole_team;
};
static_assert(sizeof(Drawn) == 0x50);

// The men of one line, from left to right.
struct MenOfALine {
  struct Man {
    uint8_t place, kind;  // in the team, 0 to 10; what the coach wants him to be there
    uint8_t unknown_02[2];
    float across;
  } man[kTeamSize];
  uint8_t men, on_the_pitch, unknown_5A[2];
  float depth_kept;
  float left, right;  // how far the line reaches
};
static_assert(sizeof(MenOfALine) == 0x68 && offsetof(MenOfALine, men) == 0x58 && offsetof(MenOfALine, left) == 0x60);
struct MenByLines {
  MenOfALine line[kLines];
};

struct Shape {
  uint64_t pitch, ball, team, unknown_18, analysis, match, men[kPlayers], squad, ball_events, tuning, teams;
  float ball_x, ball_from_middle, ball_z;  // x in the team's frame, z in the world's; at a dead ball the place the team lines up by (0x1405F95A0)
  uint8_t with_the_ball, unknown_10D[3];
  int32_t side;
  uint8_t unknown_114[4];
  const MenByLines* by_lines;
  const Drawn* drawn;
  const int32_t* kinds;  // of every man, 0 is the goalkeeper
  float opponents_line, hand;
  uint8_t by_hand, unknown_139[7];

  float Direction() const { return At<int8_t>(team + kTeamDirection); }
  float OfPitch(uint64_t what) const { return At<float>(pitch + what); }
  float OfTuning(uint64_t offset) const { return At<float>(tuning + offset); }  // basePosition.o
  bool SwitchedOn(uint64_t offset) const { return At<uint8_t>(tuning + offset) != 0; }
  int Player(int place) const { return side * kTeamSize + place; }
  bool IsOnThePitch(int place) const { return (uint32_t(Player(place)) <= 21 && At<uint8_t>(match + kMatchOnPitch + Player(place)) != 0); }
  bool InPlay() const { return At<int32_t>(match + kMatchPlay) == kInPlay; }
  int AttackLevel() const { return At<int32_t>(team + kTeamAttackLevel); }
  int ComLevel() const {
    constexpr int kSteps = 100;
    return At<uint8_t>(team + kTeamNoComLevel) ? 0 : At<int32_t>(team + kTeamComLevel) / kSteps;
  }

  // One of the five numbers on the team sheet, of the plan that is on.
  int Setting(SheetNumber which) const {
    constexpr uint64_t kNumbers = 4;
    constexpr uint32_t kPlans = 3, kPerPlan = 5;
    const uint64_t sheet = team + kTeamSheet;
    const uint32_t plan = At<uint32_t>(sheet);
    return plan < kPlans ? At<uint8_t>(sheet + kNumbers + kPerPlan * plan + which) : 0;
  }
  int Setting(PesState& s, SheetSwitch which) const { return Call<int32_t>(s, pes_fn_140A62180, teams, side, int(which)); }
  bool Told(PesState& s, Instruction what, uint32_t man = kWholeTeam) const { return Call<bool>(s, pes_fn_140A63950, teams, side, int(what), man); }
  // INF: the coach drew one formation with the ball and another without it, and wants both; a byte for each plan (0x1408C5900). PES takes the drawing of
  // the phase it draws in any case (0x1404F5F10); this only decides how closely it keeps to it.
  bool HasFluidFormation() const {
    constexpr uint64_t kFluid = 0x1469;
    constexpr uint32_t kPlans = 3;
    const uint64_t sheet = team + kTeamSheet;
    const uint32_t plan = At<uint32_t>(sheet);
    return plan < kPlans && At<uint8_t>(sheet + kFluid + plan) != 0;
  }
};
static_assert(offsetof(Shape, squad) == 0xE0 && offsetof(Shape, teams) == 0xF8 && offsetof(Shape, with_the_ball) == 0x10C && offsetof(Shape, side) == 0x110 &&
              offsetof(Shape, by_lines) == 0x118 && offsetof(Shape, kinds) == 0x128 && offsetof(Shape, opponents_line) == 0x130 && offsetof(Shape, by_hand) == 0x138);

// The lines as PES keeps them for each phase, in the copy of the team it works on.
struct Band {
  float front, rear, left, right;
  uint8_t men, on_the_pitch, unknown_12[2];
};
struct Bands {
  Band line[kLines];
};
static_assert(sizeof(Bands) == 0x3C);
inline constexpr uint64_t kTeamDrawnPlaces = 0x3A9C, kTeamPlacesMoved = 0x3BA4 /* as drawn, after men have changed places */, kTeamBands = 0x7B10;
inline Bands& BandsOf(uint64_t team_copy, const Shape& shape) { return At<Bands[2]>(team_copy + kTeamBands)[shape.with_the_ball]; }

// By what a man is in the formation (kinds 1 to 9; INF 3 to 6 midfielders, 7 to 9 forwards).
inline Line LineOf(int kind) {
  if (kind >= 3 && kind <= 6) return kMidfielders;
  return kind >= 7 && kind <= 9 ? kForwards : kDefenders;
}

inline uint64_t AddressOf(const auto& v) { return reinterpret_cast<uint64_t>(&v); }
inline uint64_t Main() { return At<uint64_t>(kMatchMain); }
inline bool IsPlayer(uint32_t number) { return number < kPlayers; }
inline int Other(int side) { return side == 0; }

}  // namespace pes::shape
