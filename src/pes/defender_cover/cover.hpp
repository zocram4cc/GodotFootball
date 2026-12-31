// Who covers the man at the carrier and where: PES's pass 0x1406315B0 and the functions only it calls. The match is read where it lies:
// pes_adapter.cpp holds the pass and what PES's functions are asked, when.cpp whether there is cover, places.cpp where the two stand, men.cpp who
// takes the places.
#pragma once
#include "../angles.hpp"
#include "../defence_match.hpp"
#include "numbers.hpp"

// PES's functions that are still translated and asked from here (defence_match.hpp declares the rest).
#define PES_FUNCTIONS(X)                                                                                                                         \
  X(140470EB0) X(1406405C0) X(140697560) X(1408C52E0) X(14063FA70) X(140A40000) X(140A40820) X(140A42940) X(140A42A30) X(140A42A40)             \
  X(140A42B50) X(140A42B80) X(140A4F1E0) X(140A4FEA0) X(140A53DF0) X(140A57720) X(140A62140) X(140A62780) X(140A6C6D0) X(140A72E70)             \
  X(140A72FB0) X(140A74EC0) X(140A75740) X(140A8F7C0) X(140A92950) X(140A92C80) X(140A92D40) X(140CA1A50) X(141E5D4C0) X(141F9C3B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::defender_cover {

using pes::At;
using pes::defence::Vec3;

inline constexpr uint32_t kNoMan = 0xFF;  // a number in the team; also "nobody" among all players
inline constexpr int kPlaces = 2, kBackLine = 0, kMidfield = 1, kForwardLine = 2, kNoLine = 3;

// What the pass works out for a team, as PES keeps it between its turns (the pass's record, +0x14). Places are in the team's frame.
struct Cover {
  int32_t covered = kNoMan;  // the man covered, by his number in the team
  Vec3 seed;                 // the point the places are measured from, in the world
  int32_t line = kNoLine;    // whose place the cover takes
  int32_t men[kPlaces] = {kNoMan, kNoMan};
  Vec3 places[kPlaces];  // in the team's frame
  uint8_t open = 0;      // a bit for each place
  uint8_t on = 0;        // the team covers
  uint8_t well_placed = 0;  // the covered man stands between ball and goal
  uint8_t unused = 0;    // PES reads it and never sets it
};
static_assert(offsetof(Cover, line) == 0x10 && offsetof(Cover, places) == 0x1C && offsetof(Cover, open) == 0x34 && sizeof(Cover) == 0x38);

struct CoverMemory {
  int32_t kept[kPlaces];    // who had each place
  int32_t covered;          // whom they covered
  uint32_t waits[kPlaces];  // turns before a changed man is told
  Cover last;
};
static_assert(sizeof(CoverMemory) == 0x4C && offsetof(CoverMemory, last) == 0x14);

// One line of the team as the shape has drawn it, +0x8758 and on.
struct LineBlock {
  float front, rear, left, right;
  uint8_t men, on_the_pitch, unknown_12[2];  // the second INF
};
static_assert(sizeof(LineBlock) == 0x14);

// Where things lie in a team (the rest is in defence_memory.hpp).
inline constexpr uint64_t kTeamLineBlocks = 0x8758, kTeamBackLineRear = 0x875C, kTeamBackLineStood = 0x8884, kTeamBackLineAsked = 0x8888, kTeamMidfieldAsked = 0x888C;
inline constexpr uint64_t kTeamStaysUp = 0x4B48;  // INF: a man who is not called back once the ball is well past his place
inline constexpr uint64_t kTeamBlockWay = 0x6EC;  // 2 (INF): the way to block runs across
inline constexpr int kBlockAcross = 2;
inline constexpr uint64_t kTeamShape = 0xC48;     // what PES hands its questions about the lines
inline constexpr uint64_t kTeamFormationPlaces = 0x4B4C;  // where each man's formation wants him, in the world
inline constexpr uint64_t kAnalysisNextMan = 0x2483C;  // who is next at a loose ball
// Beside kAnalysisOffsideLines (the depth of each team's back line) and as far apart: of its front and middle lines.
inline constexpr uint64_t kAnalysisFrontLines = 0x38, kAnalysisMiddleLines = 0x3C;
inline constexpr uint64_t kThinksPlace = 0x12B0;  // where his formation wants him
inline constexpr uint64_t kEventRestartKind = 0x1C, kEventType = 0x00;
inline constexpr uint64_t kFieldHalfAcross = 0x04, kFieldGoalAreaLine = 0x10;  // 34.06, 47.06 m

// Both teams' `teams`, their constants and the side that defends: what PES hands every function of this.
struct Context {
  uint64_t teams, constants;
  int32_t side;
};

class Covering : protected pes::defence::Match {
 public:
  Covering(PesState& s, const Context& context);
  // The pass: `memory` of this team, `working` the copy of the team PES writes the orders into.
  void Run(CoverMemory& memory, uint64_t working);
  // Is the covered man, as he will be in a moment, between ball and goal (0x140630150)?
  bool IsWellPlaced(uint32_t player, bool was);
  // How far upfield the ball may be for the team to cover (0x14062ACF0).
  float LineOfCover();

 private:
  // when.cpp
  bool IsOn(const Cover& cover, bool was);
  float SliderLine();
  int LineToCover(const Cover& cover, int line_before);

  // places.cpp
  Vec3 SeedPoint(const Cover& cover);
  void SetPlaces(Cover& cover);
  Vec3 Place(const Cover& cover, bool first);
  float Distance(const Vec3& seed);
  float FarFromOurGoal(const Vec3& seed);
  float FloorOfCover(const Cover& cover);
  bool HighBallAtOurGoal(int line);
  float BackTurnedToGoal(const Vec3& own, float share);
  void TurnTheInnerMan(Cover& cover, int i);
  uint8_t OpenPlaces(const Cover& cover, uint8_t open_before);
  void KeepHisWidth(Cover& cover, int i);
  void StayByTheLine(Cover& cover, int i);
  void StayInTheMiddle(uint32_t player, Vec3& place);
  void SlideWithHisMan(Cover& cover, int i);

  // men.cpp
  void Fill(const CoverMemory& memory, Cover& cover);
  uint32_t Search(const CoverMemory& memory, const Cover& cover, int i);
  uint32_t NearestInstead(const CoverMemory& memory, const Cover& cover, int i);
  void Remember(CoverMemory& memory, const Cover& cover);
  bool CanBeCovered(const Cover& cover, int i);
  bool IsNearestAllowed(const Cover& cover);
  bool MayTakeAClosedPlace(const Cover& cover, uint32_t player, int i);
  bool IsOutsideAWideMan(const Cover& cover, uint32_t player, int i);
  bool IsTooWideForTheBackLine(const Cover& cover, const Cover& last, uint32_t player, int i);
  bool IsHardPenalised(const Cover& cover, const Cover& last, uint32_t player, int i);
  bool MustNotLeaveHisLine(const Cover& cover, int i, uint32_t player);
  bool IsOnHisWayHome(const Cover& cover, const Cover& last, uint32_t player, int i);

  // What is read of the match.
  float Field(uint64_t what) const { return At<float>(At<uint64_t>(pes::defence::Main() + pes::defence::kMainField) + what); }
  Vec3 Own(const Vec3& world) const { return {world.x * forward_, world.y * forward_, world.z * forward_}; }
  uint32_t Player(int number) const { return uint32_t(side_ * pes::defence::kTeamSize + number); }
  int LineOf(int number) const { return At<int32_t>(team_ + pes::defence::kTeamLines + pes::defence::kLineBytes * number); }
  int PlaceInLine(int number) const { return At<uint8_t>(team_ + pes::defence::kTeamLines + 4 + pes::defence::kLineBytes * number); }
  const LineBlock& Block(int line) const { return At<LineBlock>(team_ + kTeamLineBlocks + sizeof(LineBlock) * line); }
  const Vec3& FormationPlace(int number) const { return At<Vec3>(team_ + kTeamFormationPlaces + sizeof(Vec3) * number); }
  int RoleOf(int number) const { return At<int32_t>(team_ + pes::defence::kTeamPositions + 4 * number); }  // 0 the goalkeeper
  // Analysis of this team: the depth of its front, middle and back lines, in the world.
  float ShapeFront() const { return At<float>(analysis_ + kAnalysisFrontLines + pes::defence::kOffsideLineBytes * side_); }
  float ShapeMiddle() const { return At<float>(analysis_ + kAnalysisMiddleLines + pes::defence::kOffsideLineBytes * side_); }
  float ShapeBack() const { return At<float>(analysis_ + pes::defence::kAnalysisOffsideLines + pes::defence::kOffsideLineBytes * side_); }
  float DistanceToBall(uint32_t player) const;
  float RawBearing(float from_x, float from_z, float to_x, float to_z);  // 0 to 360, 0 if both are one point
  bool IsOnTheBallSide(int number, bool strict);                          // of his line (0x1406405C0)
  float Turned(float from, float to, float by) { return pes::Call<float>(s_, pes_fn_140A92950, from, to, by); }
  int AreaOf(const Vec3& point);                                          // of the pitch, towards our end (0x140A4F1E0); 2 is our box (INF)
  void GiveTheOrders(const CoverMemory& memory, Cover& cover, uint64_t working);

  const Settings& Set();  // defenceCover.o, asked for when first needed (PES's other callers give no constants)

  const Context context_;
  const uint64_t team_;
  const float forward_;
  const Settings* settings_ = nullptr;
};

// a is more than k metres deeper than b, for a team attacking along `forward` (0x140A4C720).
inline bool Deeper(float a, float b, float forward, float k = 0) { return forward * b > (forward * k + a) * forward; }
inline float Sign(float x) { return 0.0f > x ? -1.0f : 1.0f; }

}  // namespace pes::defender_cover
