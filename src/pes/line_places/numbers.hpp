// Every number that puts the men of the team without the ball to their places within the lines. Metres in the team's own frame: along the pitch 0 is the
// halfway line and more is nearer to the opponents' goal; across it 0 is the middle.
#pragma once

namespace pes::line_places {

// What PES loads from constant_team.bin (basePosition.o), under the file's names in the comments. A patch may change them.
struct Tuning {
  bool stretches_the_drawing;     // defenceFormationTest1: every man keeps the depth the coach drew, the whole formation stretched between the lines
  bool follows_the_drawing;       // defenceFormationTest2: a team with a fluid formation keeps more of what the coach drew for play without the ball
  bool equal_distances;           // dfForceAverageZ: the men of a line stand at equal distances
  // A man inside the back line or the midfield moves over to where the ball is across the pitch
  bool moves_over;                // dfAdjustZ
  float moves_over_from;          // dfAdjustZCheckWidthMin: not when he is as near as this
  float moves_over_to;            // dfAdjustZCheckWidthMax: so many metres farther away he does not either
  float moves_over_depth_full;    // dfAdjustZCheckLenMin: in full with the ball so near along the pitch
  float moves_over_depth_none;    // dfAdjustZCheckLenMax
  float moves_over_percent;       // dfAdjustZRateMax: of the metres beyond the first limit
};

// The rest is in PES's program (0x140682770, 0x140687FB0, 0x1406855F0).

// --- The lines come up and go back with the men
inline constexpr float kManCounts_m = 4;               // a man farther from the line than this counts as so far from it
inline constexpr float kBehindTheMen_m = 4;            // the back line is wanted at most so far behind where its men are
inline constexpr float kBehindTheMenByHand_m = 15;     // INF: the same with the line set by hand
inline constexpr float kBehindTheBall_m = 6;           // but always so far behind the ball
inline constexpr float kHighestLine_m = -5;
// The concept "line up" of Frontline Pressure
inline constexpr float kLineUp_m = 7, kLineUpBeforeBall_m = 5;  // up by so much, at most so far past the ball
// The instruction Deep Defensive Line
inline constexpr float kDeepLine_m = 5;                // down by so much at most
inline constexpr float kLooksAtGoal = 60, kLooksAway = 120;  // degrees between the look of the man on the ball and his way to our goal: in full, not at all
inline constexpr float kDeepFromBox_m = 5;             // from the ball so far inside our box to its edge
inline constexpr float kInsideTheBoxShare = 0.5f;      // of it for a line that is in the box already

// --- How deep the men stand within their line
inline constexpr float kMiddlePercent = 50, kRearPercent = 100;
inline constexpr float kCounterTarget_m = 10;          // Counter Target: a midfielder or defender stands so much farther up
inline constexpr float kWideFrom_m = 10, kWideTo_m = 22;  // the ball so far from the middle: the midfielders inside the line drop
inline constexpr float kNearMidfielderDrops = 0.5f;    // of the way to the rear edge the one next to the ball; the others up to twice that
// Forwards: from the rear edge at the lowest attack level to the front edge at the highest
inline constexpr int kMenWithWings = 3, kAllForwardLevel = 4, kAttackingLevel = 3;
inline constexpr float kWingerFarFromBall = 0.65f, kWingerNearBall = 0.2f;  // of that way for the outer men of three
// Full backs of an attacking team
inline constexpr float kFullBackBallNear_m = 25, kFullBackBallFar_m = 35, kFullBackUp_m = 10;  // the ball ahead of our offside line; up by so much
// A fluid formation
inline constexpr float kFluidWinger = 0.5f;
inline constexpr float kFluidBehindBall = 0.7f;        // of the way to the rear edge for midfielders with the ball behind them
inline constexpr float kDrawnDepthCounts_m = 2.5f;     // a line drawn flatter than this stands flat
inline constexpr float kLeastDrawnDepth_m = 3.8f;      // a midfield drawn deeper is at least so deep

// --- Across
inline constexpr float kLoneManFromLeft = 0.4f;        // of the line's width from its left end with the ball on the right; from the right with it on the left
inline constexpr float kLoneManFromLeftBallLeft = 0.6f;
inline constexpr float kMovesOverBallFrom_m = 10, kMovesOverInsideTouchLine_m = 2;  // the ball so far from the middle

// --- What others read of the lines
inline constexpr float kRetreats_m = 5;                // INF: added while the team retreats

}  // namespace pes::line_places
