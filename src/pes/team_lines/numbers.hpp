// Every number that places the three lines of a team. Metres along the pitch are the team's own: 0 is the halfway line, more is nearer to the
// opponents' goal.
#pragma once

namespace pes::team_lines {

// What PES loads from constant_team.bin (basePosition.o), under the file's names in the comments. A patch may change them.
struct Tuning {
  // Back line without the ball
  float highest_line_ball_shift;     // dfLineCenterAdjustMax: more negative, and the line is at its highest with the ball less far up
  float deepest_line_ball_shift;     // dfLineCenterAdjustMin: more negative, and the line leaves its deepest place earlier
  float frontline_pressure_shift;    // adjustDefenceLine_ForeCheck: added to both for Frontline Pressure
  float all_out_defence_shift;       // adjustDefenceLine_Retreat: added to both for All-out Defence
  float attacking_level_shift;       // adjustDefenceLine_strategy_defensive: taken off both at the attack levels above normal
  float raised_line_shift;           // adjustDefenceLine_strategy_levelup: added to both for a team told to raise its line
  float distance_to_ball;            // marginTargetLineX: the line stays so far from the ball, negative is behind it
  int distance_to_ball_varies;       // keepDfTargetLineX: above 0, that distance follows the man on the ball
  // Length of the block without the ball, back line to forwards
  float length_frontline_pressure;   // lengthDf
  float length_all_out_defence;      // lengthDf_Retreat
  float length_all_back;             // lengthDf_SuperRetreat: at the lowest attack level
  float shorter_per_compactness;     // adjustXCompactFW: metres off the length per step of Compactness
  // Midfield without the ball; percent of the way from the back line to the forwards
  float midfield_percent;            // closeRate_DF_FW
  float midfield_percent_deep;       // closeRate_DF_FW_Retreat: with the ball close to the own offside line
  float midfield_drops_behind_ball;  // closeRate_MF_adjustX: percent off as the ball comes down the own half
  float midfield_percent_cautious;   // adjustCloseRate_stratagy_defensive: percent more at the normal attack level and below
  float midfield_drops_cautious;     // closeRate_MF_adjustX_stratagy_defensive: percent off there with the ball at the own box
  float midfield_depth;              // baseMfTargetLineWidth: metres from its front to its rear
  float midfield_rear_drops;         // mfAdjustMaxRateX: with the ball near the own offside line the rear drops by this share of the gap to the back line
  float gap_to_midfield;             // minDistMF_DF: least metres between back line and midfield
  float gap_to_midfield_cautious;    // minDistMF_DF_stratagy_defensive: the same at the normal attack level and below
  bool follows_the_drawing;        // defenceFormationTest2: a team with a fluid formation keeps more of what the coach drew for play without the ball
  // Corrections of the back line
  float cover_drop_divisor;          // coverLimitXRate: a covering midfielder may pull his line down by the gap to the back line over this
  float few_are_back;                // mfLineScore_adjustMax: up to this score of midfielders back in place the back line steps up in full
  float step_up_divisor;             // adjustDiv: by the gap to the midfield over this
  // With the ball
  float length;                      // lengthOf: back line to forwards
  float shorter_by;                  // dfLineRate: half of this share is taken off the length
  float shorter_by_short_goal_kick;  // dfLineRate_goalKick: the same while a short goal kick is taken
  float forwards_deepest_ball;       // adjustBackOF: metres from the own box where the ball leaves the forwards at their deepest
  float forwards_highest_ball;       // adjustFrontOF: metres from the opponents' box where they are fully up
  bool forwards_go_up_late;          // xposiRateCustom: first slowly, then fast
  float kick_off_line;               // kickoffDfLineX: the back line at the own kick-off
  float midfield_share_throw_in;     // freeKickAdjustRateX_MF: at a throw-in, 1 is up with the forwards
  float gap_midfield_to_forwards;    // minDistMF_FW: least metres
  // How much of the depth the coach drew within a line is kept, 0 is flat
  float defenders_depth;             // dfGroupRate, without the ball
  float midfielders_depth;           // mfGroupRate, without the ball
  float forwards_depth;              // fwGroupRate, with the ball
};

// The rest is in PES's program, 0x1405F9EB0 and what it calls.

// --- What the coach sets
inline constexpr float kLowestSetting = 1, kHighestSetting = 10;  // of Defensive Line
inline constexpr float kAllBack = 0, kNormalLevel = 2, kAttackingLevel = 3, kAllForward = 4;  // attack level

// --- Back line without the ball
inline constexpr float kHighestLineBall = 0.6f, kDeepestLineBall = -0.2f;  // of half the pitch: the ball's places for the highest and the deepest line
inline constexpr float kSettingRaisesPressing_m = -10;   // by the highest Defensive Line with Frontline Pressure, the ball's two places move so far
inline constexpr float kSettingLowersRetreat_m = 5;      // by the lowest with All-out Defence
inline constexpr float kInsideTheBox_m = 1;              // the deepest line stands so far inside the own box
inline constexpr float kGegenpressLine_m = 5;            // up from there while pressing the ball back
inline constexpr float kHighestLine_m = -5;              // the ball far up
inline constexpr float kNormalLevelDrops_m = -5;         // at the normal attack level
inline constexpr float kDefensiveLevelDrops_m = 3.75f;   // at the level below and at the lowest
inline constexpr float kGoalKickDrops_m = 5;             // at a goal kick, at the lowest level; half of it one above
inline constexpr float kOffsideTrapUp_m = 15;            // a sprung offside trap: so far up from where the line was
inline constexpr float kHandSetMiddle = 0.5f, kHandSetUp_m = 15, kHandSetDown_m = 7.5f;  // INF: a line set by hand, 0 to 1
inline constexpr float kHandSetFreeKick_m = 4;            // INF: then the line may stand so far inside the box at a free kick
inline constexpr float kThrowInAhead_m = 2, kThrowInBehindSpot_m = 10;  // throw-in against: 2 m up from the rearmost man, but no farther than 10 behind the spot

// --- Distance to the ball
inline constexpr float kBallGone_m = 4;                  // the ball so far ahead of the line counts as before it; the deep line closes up to this
inline constexpr float kPlayedAwayTurn = 135;            // degrees from our goal: the ball goes away
inline constexpr float kPlayedAwaySpeed_kmh = 30;        // PES divides by the logic frames again: any rolling ball is fast enough
inline constexpr float kPlayedAwayShare = 0.5f;          // of the distance is then kept
inline constexpr float kFacesUs = 65, kFacesAway = 180;  // degrees between the man's look and our goal: full distance, none
inline constexpr float kDeepPlayedAwayTurn = 100, kDeepPlayedAwaySpeed_mPerS = 5.55555582f;  // 20 km/h: a deep line comes up at once
inline constexpr float kDeepFacesUs = 100, kDeepFacesAway = 135;  // degrees: it stays, it comes up in full

// --- Length without the ball
struct ByComLevel { int below; float longer_m; };
inline constexpr ByComLevel kWeakTeamsAreLonger[] = {{1, 10}, {2, 7.5f}, {3, 5}, {4, 2.5f}};
inline constexpr float kForwardsAtCorner_m = -5;         // metres, before their limits
inline constexpr float kForwardsOutOfCircle_m = 3;       // never farther back than this from the centre circle's own end

// --- Depth of the forwards without the ball, front to rear
inline constexpr float kLeastDepth_m = 3;
inline constexpr float kCornerDepth_m = 10;
inline constexpr float kForwardsDepth_m = 5;
inline constexpr float kDeeperWithDeepBall_m = 9, kDeeperCautious_m = 14;  // more with the ball at the own box; the second at the normal attack level and below
inline constexpr float kDeepBallBehindBox_m = 5, kDeepBallEnds_m = -15;
inline constexpr float kForwardsBehindCircle_m = 12;     // their rear is never deeper than so far behind the centre circle

// --- Midfield without the ball
inline constexpr float kNearOffsideLine_m = 20, kFarFromOffsideLine_m = 30;  // the ball ahead of the own offside line
inline constexpr float kBlockPercent = 40;               // All-out Defence, Swarm the Box, and every team at the normal attack level or below
inline constexpr float kHalfwayPercent = 50;             // above it, with the ball far away
inline constexpr float kFreeKickPercent = 20;            // more against a long free kick from the own half
inline constexpr float kFreeKickFull_m = -5, kFreeKickNone_m = 10;
inline constexpr float kBallInBox_m = 15, kBallInHalf_m = -5;  // from 5 m inside the own half to 15 m before the own box the midfield drops
inline constexpr float kGoalKickPercent = 30;            // against a long goal kick at most
inline constexpr float kCautiousDropFull_m = 2, kCautiousDropNone_m = 8;  // the ball so far out of the own box
inline constexpr float kFluidDepthNone_m = 5, kFluidDepthFull_m = 12, kFluidPercent = 10, kFluidRearDrops = 0.65f;  // by the drawn depth of the midfield
inline constexpr float kBackLineDepth_m = 3, kBackLineReachPercent = 50;  // front of the back line: 3 m up, at most half the way to the midfield
inline constexpr float kWideNone_m = 10, kWideFull_m = 22, kWideRearDrops = 0.06f;  // the ball so far from the middle: the midfield's rear drops
inline constexpr float kRearDropsFar_m = 40;             // midfield_rear_drops ends with the ball so far ahead of the own offside line; in full up to kNearOffsideLine_m
inline constexpr float kGapWhenSwarming_m = 2, kGapGoalKick_m = 5;   // instead of gap_to_midfield
inline constexpr float kTrapGap_m = 6;                   // INF: with the offside trap sprung

// --- Corrections of the back line
inline constexpr int kCoverAfterKickOff_s = 4;           // no drop for a covering man before
inline constexpr float kNobodyCovers_m = 200;
inline constexpr float kCoverDrop_m = 6;                 // the back line drops for a covering man at most
inline constexpr float kBack_m = 2, kStillUp_m = 8, kBackScore = 100;  // a midfielder up to 2 m ahead of his line's rear is back, one 8 m ahead not at all
inline constexpr int kMidfieldersCounted = 3;
inline constexpr float kEnoughAreBack = 200;             // of those three hundreds: the back line stays

// --- With the ball
inline constexpr float kFrontAtLevel_m = 8, kFrontAtLowest_m = -4;  // the forwards at their deepest: -4 m at the lowest attack level, 4 at the highest
inline constexpr float kLevelStopped = 0.7f, kLevelStoppedLeast = 0.5f;  // at dead balls but throw-ins: 0.7 of the level, half at least
inline constexpr float kFrontPastBox_m = 7;              // the forwards at their highest: so far inside the opponents' box
inline constexpr float kThrowInPastSpot_m = 2;           // a throw-in takes them at most so far past the penalty spot
inline constexpr float kHoldAfterKickOff_m = 20;         // they come up so much later after a kick-off
inline constexpr float kHoldFull_s = 5, kHoldEnds_s = 8;
inline constexpr float kThrowInFull_m = 10, kThrowInDrops_m = 6;  // a throw-in: down by 6 m unless near the opponents' box
inline constexpr float kGoalKickLength_m = 33;           // from a goal kick on the block is at most so long
inline constexpr float kGoalKickCloseLine_m = 18, kGoalKickForwards_m = 20;
inline constexpr float kStoppedGoalKickForwards_m = 12;
inline constexpr float kGoalKickShare = 0.5f;            // shorter_by at a long goal kick
inline constexpr float kBackLinePastHalfway_m = 2;       // never farther up
inline constexpr float kThrowInBehind_m = 5;             // INF: at a throw-in the back line stays so far behind the spot
inline constexpr float kCornerBehind_m = 10, kCornerHighest_m = 10;  // so far behind the opponents' rearmost place at a corner
inline constexpr float kMidfieldFromBox_m = 10;          // with the ball from so far inside the own box to the opponents' box the midfield goes up
inline constexpr float kMidfieldDeepestPercent = 50;     // not deeper than halfway from the own box line to the penalty spot

}  // namespace pes::team_lines
