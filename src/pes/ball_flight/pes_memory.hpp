// PES's own records of the ball, as they lie in its memory. The offsets are PES's: the static_asserts keep them.
#pragma once
#include <cstddef>
#include <cstdint>

namespace pes::ball_flight {

// Metres; x along the pitch, y up, z across. Speeds in m/s.
struct Vec3 {
  float x, y, z;
};

struct Quaternion {
  float x, y, z, w;
};

inline constexpr int kSurfaces = 6;  // the columns of the ground's tables
inline constexpr int kNormalSurface = 1;  // what a surface past the tables counts as
inline constexpr int kWobbles = 6;

// The ball at one moment. The match's ball has one at +0x64; everyone who asks "where will it be" copies it and steps the copy.
struct BallState {
  Vec3 position;            // of the ball's middle
  Vec3 velocity;
  Vec3 spin;                // axis times rate, in units of kSpinUnit_radPerS; right-handed
  uint32_t unknown_24;
  float wobble_time;        // seconds a ball without spin has flown: picks the wobble
  Vec3 wobble[kWobbles];    // such a ball's spin of the moment, one every kWobblePeriod_s
  uint8_t wobbles;          // 1: struck without spin, until it touches the ground
  uint8_t unknown_75;
  uint8_t unused_76[2];
  uint32_t surface;         // the ground's column in BallConstants, from the pitch's and the weather's setting
  Quaternion orientation;
  float unknown_8C[2][16];  // two matrices the flight does not touch
};
static_assert(offsetof(BallState, velocity) == 0x0C && offsetof(BallState, spin) == 0x18 && offsetof(BallState, wobble_time) == 0x28);
static_assert(offsetof(BallState, wobble) == 0x2C && offsetof(BallState, wobbles) == 0x74 && offsetof(BallState, surface) == 0x78);
static_assert(offsetof(BallState, orientation) == 0x7C && offsetof(BallState, unknown_8C) == 0x8C && sizeof(BallState) == 0x10C);

using PerSurface = float[kSurfaces];

// constant::Ball: object `ball.o` of common/match/constant/constant_match.bin, so a mod can change every value here without a build. The
// names are the game's (its developer build reads them from ball.json), its spelling included. Speeds in km/h, spins in turns per second.
struct BallConstants {
  float airRegistNormal;                 // the air's drag, times this
  float unknown_04[2];
  float boundBoundSpeedMax, boundBoundSpeedMin;  // falling speeds between which boundCheckBoundAddRate fades out
  PerSurface boundCheckBoundAddRate;     // % more bounce for a slow fall
  PerSurface boundCheckFrictionAddRate;  // % of the speed along the ground a hard fall costs
  int32_t spinLossOnImpact_pct;          // 0 in the shipped file; no name found
  float boundFrictionSpeedMax, boundFrictionSpeedMin;  // falling speeds between which boundCheckFrictionAddRate fades in
  PerSurface boundRate;                  // the bounce: upward speed for downward speed
  float boundRollMax;                    // the fastest roll the ground can give
  float boundRotationSpeedMax, boundRotationSpeedMin;  // falling speeds between which spinLossOnImpact_pct fades in
  PerSurface boundToRotationAddRateXZ;   // how far one touch turns the spin into a roll: Base, up to Base + AddRate for a hard fall
  PerSurface boundToRotationAddRateY;    // the same for the spin about the upright axis, which the ground stops
  PerSurface boundToRotationBaseXZ;
  PerSurface boundToRotationBaseY;
  PerSurface boundToRotationSpeedMaxXZ;  // the falling speeds of a hard fall and a soft one, for the two above
  PerSurface boundToRotationSpeedMaxY;
  PerSurface boundToRotationSpeedMinXZ;
  PerSurface boundToRotationSpeedMinY;
  float unknown_134[3];
  float dragSpeedMax, dragSpeedMin;      // between them the air holds a faster ball less: a hard shot stays fast
  PerSurface frictionRollRateMax;        // speed kept each step on the ground: at frictionRollSpeedMax,
  PerSurface frictionRollRateMin;        //   at frictionRollSpeedMin,
  PerSurface frictionRollRateStop;       //   and at frictionRollSpeedStop
  PerSurface frictionRollSpeedMax;
  PerSurface frictionRollSpeedMin;
  PerSurface frictionRollSpeedStop;
  int32_t gounnderprob[kSurfaces];       // one ground touch of a fast low ball in this many makes it hop
  float grounderBoundYAdd;               // the hop's upward speed, for the speed along the ground
  float grounderCTan;                    // low: at least this much faster along the ground than down
  float grounderFrictionRate;            // speed kept by a hop, times this at most
  float grounderSpeed;                   // fast: at least this
  float magnusRate;                      // how hard spin bends the flight
  PerSurface natualBoundA;               // the least rebound speed: A times the speed along the ground, plus B
  float natualBoundB;
  PerSurface natunalRollBackSpinRate;
  float naturalRoll;
  float nonSpinMax, nonSpinMin;          // speeds between which a ball without spin wobbles, harder the faster it is
  float nonSpinRate;                     // how hard
  float unknown_248[2];
  PerSurface overRotMax, overRotMin;
  int32_t pitchCondition;
  float roll;
  float rollToBoundAdd;                  // more bounce for a fast spin: all of it at rollToBoundRollMax, none at rollToBoundRollMin
  float rollToBoundRollMax, rollToBoundRollMin;
  PerSurface rollToSpeedMaxKPH;          // the speed spin can give the ball when it touches the ground,
  float rollToSpeedMaxRoll;              //   given by this spin,
  float rollToSpeedSpeedYMax, rollToSpeedSpeedYMin;  // in full for a steep fall (downward / along the ground),
  PerSurface rollToSpeedSpeedYRateBase;  //   times this for a flat one
  float unknown_2D0;
  float stopSpeed;                       // slower than this along the ground, it lies still
};
static_assert(offsetof(BallConstants, boundBoundSpeedMax) == 0x0C && offsetof(BallConstants, boundCheckBoundAddRate) == 0x14);
static_assert(offsetof(BallConstants, spinLossOnImpact_pct) == 0x44 && offsetof(BallConstants, boundRate) == 0x50);
static_assert(offsetof(BallConstants, boundRollMax) == 0x68 && offsetof(BallConstants, boundToRotationAddRateXZ) == 0x74);
static_assert(offsetof(BallConstants, boundToRotationSpeedMinY) == 0x11C && offsetof(BallConstants, dragSpeedMax) == 0x140);
static_assert(offsetof(BallConstants, frictionRollRateMax) == 0x148 && offsetof(BallConstants, gounnderprob) == 0x1D8);
static_assert(offsetof(BallConstants, grounderBoundYAdd) == 0x1F0 && offsetof(BallConstants, magnusRate) == 0x200);
static_assert(offsetof(BallConstants, natualBoundB) == 0x21C && offsetof(BallConstants, nonSpinMax) == 0x23C);
static_assert(offsetof(BallConstants, pitchCondition) == 0x280 && offsetof(BallConstants, rollToBoundAdd) == 0x288);
static_assert(offsetof(BallConstants, rollToSpeedMaxKPH) == 0x294 && offsetof(BallConstants, rollToSpeedMaxRoll) == 0x2AC);
static_assert(offsetof(BallConstants, rollToSpeedSpeedYRateBase) == 0x2B8 && offsetof(BallConstants, stopSpeed) == 0x2D4);

inline constexpr int kTrackSteps = 250;  // 4.6 s at PES's 54 steps a second
inline constexpr int kTrackBounces = 3;

// Where the ball will be: PES steps it kTrackSteps ahead when somebody touches it, and players, keepers and referee read their answers here.
struct BallTrack {
  struct Sample {
    Vec3 position;
    Quaternion orientation;
    Vec3 spin;
  };
  Vec3 crest;                            // the highest point of a ball struck upwards; y -1: none
  Vec3 slowed;                           // where it first is slower than kSlowed_mps2; not reset when it never is
  float crest_height;
  Vec3 landing[kTrackBounces];           // the bounces after it has been kLofted_m high; y -1: none
  int32_t landing_step[kTrackBounces];
  uint8_t has_landing;
  uint8_t unused_4D[3];
  Vec3 bounce[kTrackBounces];            // all bounces
  int32_t bounce_step[kTrackBounces];
  uint8_t closed;                        // 1: a step ahead adds no bounce
  uint8_t unknown_81;
  uint8_t cleared_82[4];                 // cleared with every new track
  uint8_t unknown_86[2];
  Sample sample[kTrackSteps];            // the first is the ball now
};
static_assert(offsetof(BallTrack, slowed) == 0x0C && offsetof(BallTrack, landing) == 0x1C && offsetof(BallTrack, has_landing) == 0x4C);
static_assert(offsetof(BallTrack, bounce) == 0x50 && offsetof(BallTrack, bounce_step) == 0x74 && offsetof(BallTrack, closed) == 0x80);
static_assert(offsetof(BallTrack, cleared_82) == 0x82 && offsetof(BallTrack, sample) == 0x88 && sizeof(BallTrack) == 0x2798);

}  // namespace pes::ball_flight
