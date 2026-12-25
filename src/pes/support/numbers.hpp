// Every number that says how far from the man on the ball his helper stands, and what makes a place worth going to for the others. Metres along the pitch
// are the team's own: 0 is the halfway line, more is nearer to the opponents' goal. The numbers are in PES's program, not in constant_team.bin.
#pragma once

namespace pes::support {

inline constexpr float kLeastSetting = 1, kMostSetting = 10;  // of Support Range

// --- The distance of the helper (0x1405E0C60), metres
inline constexpr float kNearest_m = 5;
inline constexpr float kBySupportRange_m = 3;                 // more at Support Range 10
inline constexpr float kInOwnHalf_m = 7;                      // more with the ball at the own back line, none near theirs
inline constexpr float kLongPass_m = 4;                       // more with Build Up on Long Pass, for a helper ahead of the ball in the own half
inline constexpr float kOwnHalfMargin_m = 10;                 // the ball so far from our back line and from their offside line
inline constexpr float kAhead = 45, kBeside = 90;             // degrees from the way of the attack: ahead up to 45, beside or behind from 90
inline constexpr float kNotBehind_m = 1;                      // more for a helper who is not straight behind the ball ...
inline constexpr float kNotBehindEnds = -0.5f;                // ... from so much of half the pitch's width inside the own half to the box
inline constexpr float kWideAtTheBox_m = 3;                   // more with the ball at the corner of their box
inline constexpr float kCornerOfTheBox_m = 5, kBeforeTheBox_m = 10;  // so far to both sides of the box's side; from so far before it
inline constexpr float kHighBall_m = 1, kHighBallFarthest_m = 5;  // the ball above 1 m: he comes to 5 m at most
inline constexpr float kWithWish0_m = 5, kLeastWithWish0_m = 9;
inline constexpr float kWithWish1_m = -5;
inline constexpr float kClose_m = -10, kLeastClose_m = 4;     // the one man who is asked to come close
inline constexpr float kLeast_m = 6;
inline constexpr float kStopped_m = 8;                        // while the ball is out of play

// --- The cost of a place (0x1405E05C0, 0x1405E0180); lower is better
inline constexpr float kFromLines_m = 5;                      // both ends of the way from our back line to theirs
// Nearness to the man on the ball costs, by Support Range
inline constexpr float kNearLongLeast = 2, kNearLongMost = 5;     // with Build Up on Long Pass
inline constexpr float kNearShortLeast = 0.5f, kNearShortMost = 2;  // on Short Pass
inline constexpr float kNearByOthers = 1, kNearByOthersDeep = 2;  // more for everybody but the helper, and more the deeper he is
inline constexpr float kNearWish0 = 10, kNearWish0Deep = 5, kNearWish1Deep = 2;
inline constexpr float kHighBallCosts = 0.5f;                 // the ball above 1 m
inline constexpr float kCrowdLong = 5;                        // mates near the place count so much with Long Pass
inline constexpr float kFar_m = 30, kFarCosts = 1000;         // wish 2: a man farther from the ball than this keeps away from everybody
// Tiki-Taka: a place without a mate near it costs less, the farther up the pitch
inline constexpr float kMateNear_m = 8, kCarrierNear_m = 5, kAloneCosts = 0.3f;
// Opponents
inline constexpr float kCentreBackCosts = 10;                 // times more for a centre back near the ball and before the man on it
inline constexpr float kCentreBackAngle = 100, kCentreBackNear_m = 30;
inline constexpr float kStaysAngle = 20, kStaysNear_m = 2;    // INF: more of both for one it already counts for
inline constexpr float kUpFrontCosts = 0.8f;                  // of it is left at the opponents' line
inline constexpr float kWish0FromLines_m = 15, kUpFrontCostsWish0 = 0.5f;

}  // namespace pes::support
