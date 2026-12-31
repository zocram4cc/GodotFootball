// The numbers of the rule that ends a run without the ball. PES's image holds them as constants of its code (pes_adapter.cpp names where the rule
// stands); distances in metres, angles in degrees, times in seconds of PES's clock.
#pragma once

namespace pes::run_stop {

// The place his formation wants him, and the line he must not be beyond.
inline constexpr float kThere_m = 1.0f;           // this near his place (think state 1) he has arrived
inline constexpr float kPastTheLine_m = 1.5f;     // arrived, this far beyond the line: the run is over
inline constexpr float kDeep_m = 2.5f;            // this far past the goal-area line (47.06 m): the run is over

// A kick of the man on the ball, by the times of its motion.
inline constexpr float kKickJustBegun_s = 0.15f;
inline constexpr float kPassAboutToLeave_s = 0.1f;
inline constexpr float kOnside_m = 0.7f;           // still counted as onside
inline constexpr float kAfterHisThink_s = 0.3f;    // after the tick his think noted (+0x14A8, INF: a fresh order), he goes on

// The distance from the ball.
inline constexpr float kStruckFrom_m2 = 15.0f;     // of a kick of kind 4 against them: this far from the ball (squared)
inline constexpr float kBesideTheBall_m = 4.0f;    // lengthwise: the reach below grows by ...
inline constexpr float kWideOfTheBall_m = 10.0f;   // ... up to here, by one metre of reach a metre
inline constexpr float kReachFall = -6.0f;         // over the metres between the two
inline constexpr float kReachAcross_m = 10.0f;     // the most that is added to the reach beside the ball
inline constexpr float kHeldReach_m = 15.0f;       // the same, of a man his order holds
inline constexpr float kReach_m = 40.0f;           // farther than this plus the added reach the ball must have gone past him ...
inline constexpr float kBallAhead_m = 8.0f;        // ... by so much
inline constexpr float kBallAheadOfCounter_m = 13.0f;

// An opponent in the way of a ball to his place.
inline constexpr float kOnTheBall_m2 = 6.25f;      // opponents nearer the ball than 2.5 m are not asked (squared)
inline constexpr float kPassSpeed_mps = 20.833334f;  // 75 km/h

// The man on the ball facing elsewhere, from far.
inline constexpr float kRunAge_s = 2.0f;           // the run's age, in whole frames of a second (both twice)
inline constexpr float kFacingAway_deg = 130.0f;
inline constexpr float kFarFromBall_m2 = 169.0f;   // 13 m
inline constexpr float kVeryFar_m2 = 1156.0f;      // 34 m
inline constexpr float kPressureCone_deg = 70.0f;
inline constexpr float kPressure_m = 6.5f;

// Away from the ball and past the offside line's side of it, with the man on the ball turned from him.
inline constexpr float kAway_m2 = 289.0f;          // 17 m
inline constexpr float kWide_m = 15.0f;            // across from the ball
inline constexpr float kNotFarBehindBall_m = -5.0f;
inline constexpr float kFacesForward_deg = 45.0f;  // of the man on the ball, from the way his team attacks
inline constexpr float kNearAcross_m = 24.0f, kTowardHim_deg = 80.0f;
inline constexpr float kInTheChannel_m = 20.0f, kBeside_m = 5.0f, kLevel_m = 10.0f, kAheadOfTheBall_m = 4.0f;
inline constexpr float kNotWellShort_m = -5.0f;    // of the ball, against the offside line's side
inline constexpr float kSideways_deg = 90.0f, kSameChannel_m = 18.0f, kSameDepthAsBall_m = 10.0f, kJustAhead_m = 15.0f;
inline constexpr float kTurnNear_m = 15.0f, kTurnFar_m = 27.0f, kTurnFall = -12.0f;  // the turn allowed him grows with nearness ...
inline constexpr float kTurnMore_deg = 35.0f, kTurnAllowed_deg = 95.0f;               // ... from 95 by up to 35
inline constexpr float kWellShortOfTheLine_m = -10.0f;
inline constexpr float kPlaceBehindHim_deg = 80.0f;

inline constexpr float kFarAcross_m = 43.0f;       // from the ball, unless it is a counter run

// The man of his side who is at the ball, or soon will be.
inline constexpr float kSettledAt_s = 0.8f;        // the run's age from which the margin below is the small one
inline constexpr float kSettledMargin_m = 0.7f, kFreshMargin_m = 1.5f;
inline constexpr int kBallSoon_s = 3;              // he can be at the ball this soon (whole seconds of frames)

// A long run, seen from a man on the ball who faces elsewhere.
inline constexpr int kLongRun_s = 4;
inline constexpr float kShortOfTheLine_m = -2.5f;
inline constexpr float kNearBall_m = 15.0f, kFarBall_m = 35.0f, kBearingFall = -20.0f;
inline constexpr float kBearingMore_deg = 100.0f, kBearingAllowed_deg = 70.0f;

// A counter run with a team-mate beside him.
inline constexpr int kCounterAlone_s = 5;
inline constexpr float kMateNear_m2 = 56.25f;      // 7.5 m
inline constexpr float kMateAhead_deg = 70.0f;     // of the way to his place

inline constexpr float kShortOfOrder_m = -8.0f;    // an order of kind 8 wants him no more than this short of the line

// The last list.
inline constexpr int kLate_s = 3;                  // whole seconds of frames
inline constexpr float kTwice_s = 2.0f;
inline constexpr float kPastTheBox_m = 10.0f;      // short of the pitch's end: a man taking a kick-kind think goes no farther
inline constexpr float kKickAcross_m = 18.0f;
inline constexpr float kByTheTouchline_m = 7.0f;   // of the pitch's half width

}  // namespace pes::run_stop
