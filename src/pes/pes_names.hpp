// PES's numbers and names for what a man does: his action (an order or a task) and the motion his body is in. No address of the match's here, so that
// rules may use them.
#pragma once
#include <cstdint>

namespace pes::defence {

// What a man is ordered to do or is doing; the numbers and names are PES's (table at 0x1434A4D50).
enum Order : int32_t {
  kNothing = 0x00, kBasePosition = 0x01, kFreeRun = 0x02, kDribbleOn = 0x03, kPassGet = 0x05, kMoveOnPass = 0x10, kMoveStopGoal = 0x0A, kWaitTimer = 0x11, kKickFeint = 0x1A, kFeint = 0x1B,
  // the kicks
  kPlayLongPass = 0x12, kPlayCross = 0x13, kPlayEarlyCross = 0x14, kClear = 0x15, kPlayShortPass = 0x16, kPlayLayOff = 0x17, kPlayThroughPass = 0x18, kPlayShot = 0x19,
  kPlaySwitchOfPlay = 0x1C,
  // without the ball
  kSpaceRunSecondLine = 0x1D, kSpaceRunChance = 0x1E, kSpaceRunCounter = 0x1F, kLineBreak = 0x20, kDiagonalRun = 0x21, kPassAndGoRun = 0x24, kOneTwoRun = 0x25, kCenteringGet = 0x26, kOverlapSideback = 0x27,
  kTeammateMoving = 0x2C,
  // defending
  kSliding = 0x30, kTackle = 0x31, kCover = 0x32, kDelay = 0x33, kPress = 0x34, kSandwich = 0x35, kMark = 0x36, kDelayMark = 0x37, kBlock = 0x38, kContact = 0x39,
  kMatchUp = 0x3A, kGoalCover = 0x3C, kPassCourseCut = 0x3D, kOverTaken = 0x5C,
  // the goalkeeper's
  kKeeperPress = 0x3E, kKeeperBasePosition = 0x3F, kKeeperPuntKick = 0x40, kKeeperThrowing = 0x41, kKeeperThrowingThrough = 0x42, kKeeperCatches = 0x43,
  kKeeperPunches = 0x44, kKeeperPunchesFar = 0x45, kKeeperDeflects = 0x46, kKeeperBlocks = 0x47, kKeeperBlocksLate = 0x48, kKeeperSnapUnder = 0x4B, kKeeperSavingMove = 0x4D,
  kKeeperAfterCatchMove = 0x4E, kKeeperDropBall = 0x4F, kKeeperMoveForFreeKick = 0x51, kKeeperPkSaving = 0x53, kKeeperPreSaveOperation = 0x55,
  // restarts, scenes, drills
  kThrowInRotate = 0x66, kDemoMove = 0x70, kDemoOutOfPlay = 0x72, kFreeTrainingBreak = 0x79, kPkNextKeeper = 0x7A, kPkAfterKicker = 0x7B, kRealData = 0x7C
};
// The motion he is in (names at 0x1434A54D8, from 0x0D on).
enum Motion : int8_t {
  kMovesNot = 0x00, kStepMove = 0x03, kLongPass = 0x08, kShortPass = 0x09, kShoots = 0x0A, kSlides = 0x0B, kSlidesAndKeeps = 0x0C, kTackles = 0x0D, kBlocks = 0x0E, kFallsDown = 0x11,
  kOvertaken = 0x14, kDodges = 0x15, kKeeperCatch = 0x38, kKeeperPunch = 0x39, kKeeperDeflect = 0x3A, kKeeperBlock = 0x3D, kKeeperPunt = 0x41, kKeeperThrowPass = 0x42,
  kKeeperPreJump = 0x47, kFallsInContact = 0x50, kTired = 0x52, kIsHurt = 0x57
};
inline constexpr int8_t kTrapMotion = 0x07, kKeeperDropBallMotion = 0x44, kThrowInLoopMotion = 0x1A, kKeeperSnapUnderMotion = 0x3B;
inline bool IsOutOfIt(int8_t motion) { return motion == kFallsDown || motion == kOvertaken || motion == kFallsInContact || motion == kTired || motion == kIsHurt; }
inline bool IsAKeepersSave(int8_t motion) { return (motion >= 0x38 && motion <= 0x3D) || motion == 0x45; }

}  // namespace pes::defence
