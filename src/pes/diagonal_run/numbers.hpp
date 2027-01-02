// The diagonal run's numbers, all PES's. Lengths in metres, bearings and turns in degrees, times in seconds. The pitch's x runs along its length,
// z across it; a team's "forward" is its sign along x (+1 or -1).
#pragma once
#include <cstdint>

namespace pes::diagonal_run {

struct Numbers {
  // Actions and states.
  static constexpr uint32_t kDiagonal = 0x21, kSecondLine = 0x1E, kPostPlayState = 0x2F, kPassStation = 1;  // OPEN what state 1 is
  static constexpr uint32_t kNoConcept = 0x30;
  static constexpr int kSwitch = 0x1F;             // OPEN what it switches
  static constexpr int kPlayingRules = 1;          // the match's rules value at which runs happen (OPEN what the others are)
  static constexpr int kGoalkeeperRole = 0;
  static constexpr uint8_t kByTheBall = 2, kOwnSearch = 3;  // which search found the man; kept per man for the movement
  static constexpr float kKeptWorth = 100.0f;      // of a man one of the searches has picked

  // A man already running.
  static constexpr float kStopNoEarlier_s = 0.2f;

  // Predictions look so far ahead: this many seconds over the frames of a second.
  static constexpr float kAhead = 0.6944444444444444f;

  // The two searches.
  static constexpr float kFirstRestAfterRun_s = 2.2f, kSecondRestAfterRun_s = 3.0f, kRestAfterPostPlay_s = 1.0f;
  static constexpr float kWrongSide = 20.0f;        // off a man's measure when he is on the far side of the ball from the middle
  static constexpr int kStateReady = 2;             // how free a state is; below this a man is not asked
  static constexpr float kJustSetOff_s = 0.2f, kStillTurning_s = 1.2f, kTurningSpeed = 8.0f;  // km/h
  static constexpr int kGoodGrade = 4;              // OPEN which ability
  static constexpr float kAtOnce = 0.0f;            // margin of the offside question
  static constexpr float kBeyondBox = 2.0f;
  static constexpr float kOwnSpotClaim = 50.0f;     // OPEN: the answer above which a man is left alone
  static constexpr float kWideRun = 20.0f, kWideCone = 80.0f;
  // Positions PES leaves out of the checks.
  static constexpr int kPositionsNotFromState1E[] = {5, 0x19, 0x15};

  // is he there already?
  static constexpr float kAheadCone = 80.0f, kFastPerFrame = 22.5f, kFastDistance = 100.0f;
  static constexpr float kHolderTurnedAway = 120.0f, kBesideBallX = 3.0f, kBesideBallZ = 1.0f, kBesideBallZMost = 3.0f;
  static constexpr float kTooNearSquared = 12.25f, kBoundaryRoom = 4.5f, kStartCone = 75.0f, kBallCone = 35.0f;
  static constexpr int kLeastGrade = 3;
  static constexpr float kProbeLength = 40.0f, kProbeWidth = 8.0f;

  // can the man on the ball serve him?
  static constexpr float kByLine = 10.0f, kHolderCone = 100.0f;

  //
  static constexpr uint32_t kRolesAlwaysGood = 0x258;  // roles 3, 4, 6 and 9, a bit each
  static constexpr float kNearSideLine = 2.0f, kLaneReach = 60.0f, kLaneWidth = 5.0f;

  // is a cross coming?
  static constexpr float kSlowTop = 18000.0f, kPerHour = 3600.0f, kStandingSpeed = 10.0f, kInwardCone = 55.0f, kForwardCone = 115.0f;

  //
  static constexpr float kMateNotBeside = 6.25f, kMateNotAway = 196.0f, kMateMargin = -7.0f, kSameLane = 15.0f;
  static constexpr uint8_t kMateState = 3;
  static constexpr int kCrowd = 2;

  // does the man on the ball see him?
  static constexpr float kTooFarSquared = 225.0f, kInFront = 45.0f, kAtHisBall = 17.0f, kTurnedFromIt = 83.0f, kSlowHolder = 15.0f;

  // is the way to him open?
  static constexpr float kBallFlight_s = 0.1f;
  static constexpr float kBackTowards = 80.0f, kNearHolder = 13.0f;
  static constexpr float kLane1Length = 50.0f, kLane2Length = 66.0f, kLane2Width = 5.0f, kLane3Length = 80.0f, kLane3Width = 3.0f;
  static constexpr float kHolderAhead = 30.0f, kHolderAtHim = 42.0f;

  // may a second-line runner turn diagonal?
  static constexpr float kPaceScale = 32.7f, kPaceDistance = 100.0f, kPaceShare = 0.9f;
  static constexpr float kMarkerFar = 16.0f, kNearBallSquared = 56.25f, kBoundaryLeft = 2.0f, kFacingForward = 45.0f;

  // which side.
  static constexpr float kHalfOfGap = 0.5f, kFromMiddle = 4.0f, kBoxDepth = 10.0f;

  //
  static constexpr float kByBallX = 3.0f, kByBallZ = 3.0f, kWellAsideZ = 6.0f, kForwardCone75 = 75.0f, kTopSpeed = 22.5f, kShareOfTop = 0.8f;

  // where to. The turn away from straight ahead and the ramps that shrink it.
  static constexpr float kLineMargin = -2.0f, kAtLine = 2.0f, kFarFromLine = 10.0f, kLineSlope = -0.125f;
  static constexpr float kTurnByRoom = 25.0f, kTurnAlways = 18.0f, kPercent = 100.0f;
  static constexpr float kPointFar = 1000.0f, kLeastAcross = 5.0f, kMostAcross = 12.0f;
  static constexpr float kKeepsGoing_s = 0.4f, kComesBack_s = 2.0f;

  // when he stops.
  static constexpr float kFarInX = 25.0f, kAwayFromHisPlace = 3.0f, kHalfwayMargin = 0.8f, kNearBallStop = 100.0f, kOnsideMargin = -2.5f;
  static constexpr float kHolderAway = 100.0f, kKind2FarSquared = 400.0f, kKind2Turned = 120.0f, kFarSquared = 144.0f, kRunLong_s = 0.7f;
  static constexpr float kLateMargin = -3.0f, kKeepPace = 0.7f, kTurnedBack = 120.0f, kBesideMargin = 3.0f;

  // its worth.
  static constexpr float kKeeperRoleMargin = -8.0f;
  static constexpr int kDefenderRoles = 3;  // roles up to this need to be onside by the margin above
  static constexpr int kNotDuring[] = {8, 0xB, 0xD};  // OPEN what each says
  static constexpr float kBehindBall = -3.0f, kAtBall = 1.0f, kGoalLineRoom = 2.5f, kCalledReach = 8.0f;
  static constexpr float kShallow = 5.0f, kDeep = 14.0f, kDepthSpan = 9.0f, kAlongBall = 15.0f, kByTouchLine = 8.0f;
  static constexpr float kShortOfTarget = 56.25f, kProbe60 = 60.0f, kProbe75 = 7.5f;
  static constexpr float kPlaceOff = 2.0f;
};

}  // namespace pes::diagonal_run
