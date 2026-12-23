#include "ground.hpp"

#include <cmath>

#include "flight.hpp"
#include "numbers.hpp"

namespace pes::ball_flight {
namespace {

constexpr float kStandsBelow_mps = 0.00100000005f;  // 0x1425A9668: no direction of travel below this
constexpr float kSpinGapSmall_rps = 1.0f, kSpinGapLarge_rps = 4.0f;  // 0x14256AE1C, 0x1425656C0
constexpr float kHopUneven = 0.300000012f;          // 0x142590D98: how much one hop differs from the next
constexpr float kUprightSpinFast = 2.5f;            // 0x14259BDE4: a small spin about the upright axis is stopped this much faster
constexpr float kUprightSpinSmall = 0.00999999978f; // 0x14256AE18: small, in BallState::spin's unit

// The part of its speed along the ground the ball keeps through this step.
float KeptSpeed(float speed_kmh, int surface, const BallConstants& tune) {
  const float middle = tune.frictionRollSpeedMin[surface];
  if (speed_kmh > middle)
    return Mix(Ramp(speed_kmh, middle, tune.frictionRollSpeedMax[surface]), tune.frictionRollRateMin[surface], tune.frictionRollRateMax[surface]);
  return Mix(Ramp(speed_kmh, tune.frictionRollSpeedStop[surface], middle), tune.frictionRollRateStop[surface], tune.frictionRollRateMin[surface]);
}

// Does a fast low ball hop off the grass here? Chance, drawn from the millimetres of the ball's x: the same shot hops the same way.
bool Hops(const Fall& fall, float along_ground, int surface, const BallConstants& tune) {
  if (!(along_ground * kKmhPerMps >= tune.grounderSpeed)) return false;
  const float vy = fall.speed_before.y;
  if (vy != 0.0f && !(-(along_ground / vy) > tune.grounderCTan)) return false;
  return int(fall.from.x * 1000.0f) % tune.gounnderprob[surface] == 0;
}

// The spin the ball wins or loses against the ground becomes speed (or the other way round), as a wheel that spins on landing.
struct SpinDrive {
  float x = 0.0f, z = 0.0f;  // m/s
  float bounce = 0.0f;       // more bounce
  bool forward = false;      // it had more topspin than its speed needs
};
SpinDrive DriveOfSpin(const Fall& fall, float along_ground, Vec3 velocity, float kept, float grip, int surface, const BallConstants& tune) {
  const Vec3 w = fall.spin;
  float ex = 0.0f, ez = 1.0f;  // the direction of travel
  if (along_ground >= kStandsBelow_mps) ex = fall.speed_before.x / along_ground, ez = fall.speed_before.z / along_ground;

  // The ball's spin as a roll forwards and a roll to the side; and the roll its speed needs. (+ 0: PES's vectors have a y of 0.)
  const float spin_rps = TurnsPerS(std::sqrt(w.z * w.z + w.x * w.x));
  const float forward_rps = TurnsPerS(-w.z * ex + 0.0f + ez * w.x);
  const float side_rps = TurnsPerS(-w.z * ez + 0.0f + -ex * w.x);
  const float roll_x = kept / kBallRadius_m * velocity.z / kept, roll_z = kept / kBallRadius_m * (0.0f - velocity.x) / kept;
  float roll_rps = TurnsPerS(std::sqrt(roll_z * roll_z + roll_x * roll_x));
  const float too_fast = roll_rps - tune.boundRollMax;
  roll_rps -= too_fast > 0.0f ? too_fast : 0.0f;

  // What drives it is the roll it came with, less the one it leaves with (all of that after a small change, half after a large one).
  const float reached_rps = (roll_rps - forward_rps) * grip + forward_rps;
  const float part = Fade(std::fabs(forward_rps - reached_rps), kSpinGapSmall_rps, kSpinGapLarge_rps) * 0.5f + 0.5f;
  const float most = tune.rollToSpeedMaxRoll;
  const float forward_change = Clamp(forward_rps - part * reached_rps, -most, most);
  const float side_change = Clamp(side_rps * grip, -most, most);

  const float steepness = along_ground != 0.0f ? std::fabs(fall.speed_before.y) / along_ground : tune.rollToSpeedSpeedYMax;
  const float flat = tune.rollToSpeedSpeedYRateBase[surface];
  const float effect = (1.0f - flat) * Ramp(steepness, tune.rollToSpeedSpeedYMin, tune.rollToSpeedSpeedYMax) + flat;
  const float speed = MpsFromKmh(tune.rollToSpeedMaxKPH[surface]);
  const float forward = effect * forward_change / most * speed, side = effect * side_change / most * speed;

  const float fast_spin = Ramp(spin_rps, tune.rollToBoundRollMin, tune.rollToBoundRollMax);
  return {forward * ex + side * ez, forward * ez + -ex * side, fast_spin * fast_spin * tune.rollToBoundAdd, forward_change > 0.0f};
}

// The ground turns the ball's spin into the roll of its speed: by `grip`, or at once.
void RollWithGround(BallState& ball, float vx, float vz, float grip, float down_kmh, int surface, const BallConstants& tune) {
  float roll_x = vz / kBallRadius_m, roll_z = (0.0f - vx) / kBallRadius_m;  // rad/s
  const float squared = roll_z * roll_z + roll_x * roll_x;
  float limit = 1.0f;
  if (squared * 0.5f * 0.5f / kPi / kPi > tune.boundRollMax * tune.boundRollMax) limit = tune.boundRollMax / TurnsPerS(std::sqrt(squared));
  roll_x = roll_x * limit * kSpinPerRadPerS;
  roll_z = roll_z * limit * kSpinPerRadPerS;
  Vec3& spin = ball.spin;
  spin.x = (roll_x - spin.x) * grip + spin.x;
  spin.z = (roll_z - spin.z) * grip + spin.z;

  // The spin about the upright axis only dies down, a small one faster.
  const float change = 0.0f - spin.y;
  const float slow = Ramp(down_kmh, tune.boundToRotationSpeedMinY[surface], tune.boundToRotationSpeedMaxY[surface]) * tune.boundToRotationAddRateY[surface] +
                     tune.boundToRotationBaseY[surface];
  const float fast = slow * kUprightSpinFast;
  const float stopped = (slow - fast) * (Ramp(std::fabs(change), 0.0f, kUprightSpinSmall) * 100.0f) / 100.0f + fast;
  spin.y = change * Clamp(stopped, 0.0f, 1.0f) + spin.y;
}

}  // namespace

void TouchGround(BallState& ball, const Fall& fall, const BallConstants& tune, bool without_spin) {
  const int surface = ball.surface < uint32_t(kSurfaces) ? int(ball.surface) : kNormalSurface;
  const Vec3 v = ball.velocity;
  const float along_ground = std::sqrt(fall.speed_before.x * fall.speed_before.x + fall.speed_before.z * fall.speed_before.z);
  const float impact_kmh = std::fabs(v.y) * kKmhPerMps;
  const bool rolls = fall.from.y == fall.floor && kRollsBelow_mps > along_ground;
  ball.position.y = fall.floor;
  ball.wobbles = 0;

  float kept = KeptSpeed(std::sqrt(v.x * v.x + 0.0f + v.z * v.z) * kKmhPerMps, surface, tune);
  float bounce = tune.boundRate[surface];
  float down = v.y;
  if (Hops(fall, along_ground, surface, tune)) {
    const float z_mm = std::fabs(fall.from.z) * 1000.0f;
    const float uneven = (z_mm - float(int(z_mm))) * kHopUneven;
    kept *= uneven * 100.0f * (1.0f - tune.grounderFrictionRate) / 100.0f + tune.grounderFrictionRate;
    down -= along_ground * tune.grounderBoundYAdd * (1.0f - uneven);
  }

  SpinDrive drive;
  float drive_kept = 1.0f;
  if (!without_spin) {
    kept *= 1.0f - tune.boundCheckFrictionAddRate[surface] / 100.0f * Ramp(impact_kmh, tune.boundFrictionSpeedMin, tune.boundFrictionSpeedMax);
    bounce *= tune.boundCheckBoundAddRate[surface] / 100.0f * Fade(impact_kmh, tune.boundBoundSpeedMin, tune.boundBoundSpeedMax) + 1.0f;
    drive_kept = 1.0f - float(tune.spinLossOnImpact_pct) / 100.0f * Ramp(impact_kmh, tune.boundRotationSpeedMin, tune.boundRotationSpeedMax);

    const float down_kmh = -(fall.speed_before.y * kKmhPerMps);
    const float grip = Ramp(down_kmh, tune.boundToRotationSpeedMinXZ[surface], tune.boundToRotationSpeedMaxXZ[surface]) * tune.boundToRotationAddRateXZ[surface] +
                       tune.boundToRotationBaseXZ[surface];
    if (!rolls) drive = DriveOfSpin(fall, along_ground, v, kept, grip, surface, tune);
    bounce += drive.bounce;
    RollWithGround(ball, drive.x * drive_kept + v.x * kept, drive.z * drive_kept + v.z * kept, rolls || drive.forward ? 1.0f : grip, down_kmh, surface, tune);

    // It leaves the ground at least this fast, however softly it came: this is what keeps a rolling ball hopping a little.
    const float least = MpsFromKmh(along_ground * kKmhPerMps * tune.natualBoundA[surface] + tune.natualBoundB);
    down = fall.dt > 0.0f ? (-least < down ? -least : down) : (least > down ? least : down);
  }

  Vec3 out;
  if (fall.dt > 0.0f) {
    out = {v.x * kept, down * -bounce, v.z * kept};
    drive.x *= drive_kept, drive.z *= drive_kept;
  } else {  // back in time: what it had before it lost this. (+ 0: a 0 of PES's vectors, which makes a -0 a 0)
    out = {v.x / kept + 0.0f, down / bounce, v.z / kept + 0.0f};
    drive.x /= drive_kept, drive.z /= drive_kept;
  }
  const float stop = MpsFromKmh(tune.stopSpeed);
  if (stop * stop > out.z * out.z + out.x * out.x) out.x = out.z = 0.0f;
  ball.velocity = {drive.x + out.x, 0.0f + out.y, drive.z + out.z};
}

}  // namespace pes::ball_flight
