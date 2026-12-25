// Every number that says how wide the lines of a team stand. Metres; half a line's width is meant wherever nothing else is said.
#pragma once

namespace pes::line_width {

// What PES loads from constant_team.bin (basePosition.o), under the file's names in the comments. A patch may change them.
struct Tuning {
  float by_compactness;              // adjustZCompact: wider by this at Compactness 1, narrower at 10
  float of_three, of_four, of_five;  // dfLineWidth_3, _4, _5: half the width of a line of so many men, five for more too
  float at_corner;                   // dfLineWidth_Corner
  float narrower_at_goal_kick;       // adjustDfLineWidth_GoalKick
  float least_gap;                   // minWidth: metres between neighbours
  float least_gap_all_back;          // minWidth_stratagy_defensive: the same at the lowest attack level
  float least_gap_goal_kick;         // minWidth_GoalKick: the same at goal kicks and corners
  float closes_up_near_ball;         // lastLineCloseMaxRate: share of the closing up that a ball near the back line brings; behind it always
  float width_when_closed;           // dfLineCloseRate: of the width is left when the line has closed up
  bool keeps_the_drawn_width;        // defenceFormationTest1: forwards as wide as drawn
  bool follows_the_drawing;        // defenceFormationTest2: a team with a fluid formation keeps more of what the coach drew for play without the ball
};

// The rest is in PES's program.

// --- Compactness (0x14063F230)
inline constexpr float kLoosest = 1, kMiddleSetting = 5.5f, kTightest = 10;

// --- Without the ball (0x140688300)
inline constexpr float kOfFewer_m = 10;                    // a line of one or two men
inline constexpr float kPenaltyBesideGoalArea_m = 6;       // against a penalty the men stand so far outside the goal area
inline constexpr float kNarrowerAllBack_m = 6;             // at the lowest attack level, half of it one above
inline constexpr float kThreeMidfieldersGoalKick_m = -2;
inline constexpr float kWidestShare = 0.85f;               // of half the pitch
inline constexpr float kWideFrom_m = 6, kWideInsideBox_m = 5;  // the ball so far from the middle begins to pull a line, 5 m inside the box's side it pulls in full
// Closing up
inline constexpr float kDeepBallEnds_m = 10;               // with the ball from the own box to here
inline constexpr float kNearLine_m = 7, kFarFromLine_m = 20;  // the ball so far from the back line
inline constexpr float kNearLineKickOff_m = 12, kFarFromLineKickOff_m = 24;  // the same for some seconds after a kick-off
inline constexpr float kAfterKickOff_s = 7;
inline constexpr float kClosedAtFreeKick = 0.4f;           // at least
struct ByComLevel { int below; float wider; };
inline constexpr ByComLevel kWeakTeamsStayWide[] = {{1, 0.4f}, {2, 0.25f}};  // more of the width left
inline constexpr float kClosesLessWhenWide = 0.6f;         // the farther out the ball, the less
// Moving over to the ball's side
inline constexpr float kPullFromBox_m = 6, kPullFull_m = 8;  // none with the ball 6 m inside the own box, all from 8 m inside the own half
inline constexpr float kThreeDefendersLater_m = 5;         // both for a back line of three or fewer
inline constexpr float kThreeDefendersPull = 0.6f;
inline constexpr float kPullAtThrowIn = 0.6f;              // at least
inline constexpr float kBallSideShare = 0.7f;              // of half the pitch the line reaches to on that side; all of it for Swarm the Box
inline constexpr int kFewDefenders = 3;
struct ByMen { int men; float share; };
// At most, by the men in the line; four and more move over in full.
inline constexpr ByMen kDefendersMoveOver[] = {{1, 0.3f}, {2, 0.5f}, {3, 0.7f}}, kMidfieldersMoveOver[] = {{1, 0.3f}, {2, 0.6f}, {3, 0.9f}};
// Forwards
inline constexpr float kForwards_m = 7;                    // at least
inline constexpr float kFluidForwards_m = 40;              // at most, for a fluid formation
inline constexpr float kForwardsReach = 0.7f, kDrawnForwardsReach = 0.55f;  // of half the pitch, on the ball's side

inline constexpr float kInsideTouchLine_m = 0.5f;

// --- With the ball, and first without it (0x1405FBE10)
inline constexpr float kWideOutsideBox_m = 3;              // the ball so far outside the box's side pulls in full
inline constexpr float kReach = 0.75f;                     // of half the pitch the midfield reaches to on the ball's side
inline constexpr float kUpFrom_m = 10, kUpTo = 0.75f;      // the ball from 10 m into the other half to this share of the way to the box draws the lines in
inline constexpr float kPercentToBox = 40;                 // the midfield then narrows to between the goal area's side and the box's
inline constexpr float kForwardsPercentToBox = 80;         // the forwards reach to so far between the two on the ball's side
inline constexpr float kFarForwards = 0.5f;                // of the goal area's half width, on the other side
inline constexpr float kFarDefender_m = 5;                 // from the middle, on the other side
inline constexpr float kDefendersPercentToTouchLine = 15;  // past the box's side, on the ball's

// --- As drawn (0x1405FA7C0)
inline constexpr float kSingleManReaches_m = 3;

}  // namespace pes::line_width
