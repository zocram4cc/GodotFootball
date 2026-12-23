#include "track.hpp"

#include <algorithm>
#include <cstring>
#include <iterator>

namespace pes::ball_flight {
namespace {

constexpr Vec3 kNone = {0.0f, -1.0f, 0.0f};
constexpr int kLastSample = kTrackSteps - 1;

BallTrack::Sample SampleOf(const BallState& ball) { return {ball.position, ball.orientation, ball.spin}; }

void Clear(BallTrack& track) {  // not `slowed`: PES leaves the last track's
  track.crest = kNone;
  track.crest_height = 0.0f;
  std::fill(std::begin(track.landing), std::end(track.landing), kNone);
  std::fill(std::begin(track.landing_step), std::end(track.landing_step), 0);
  track.has_landing = 0;
  std::fill(std::begin(track.bounce), std::end(track.bounce), kNone);
  std::fill(std::begin(track.bounce_step), std::end(track.bounce_step), 0);
  std::memset(track.cleared_82, 0, sizeof track.cleared_82);
}

}  // namespace

void PredictTrack(BallState& ball, BallTrack& track, float dt, const BallConstants& tune, bool pit) {
  Clear(track);
  BallState last = ball;
  int landings = 0, bounces = 0;
  bool lofted = ball.position.y >= kLofted_m, slowed = false;
  bool rising = ball.velocity.y >= 0.0f;  // still to find its crest

  for (int step = 0; step < kTrackSteps; ++step) {
    track.sample[step] = SampleOf(ball);
    if (step == kLastSample) last = ball;
    const float fell_mps = ball.velocity.y;
    Step(ball, dt, tune, {.pit = pit, .keep_first_speed = step == 0});

    const int sample = std::min(step + 1, kLastSample);
    if (ball.position.y >= kLofted_m) lofted = true;
    if (0.0f > fell_mps && ball.velocity.y > 0.0f) {
      if (lofted) {
        if (landings == 0) track.has_landing = ball.position.y >= 0.0f;
        if (landings < kTrackBounces) track.landing[landings] = ball.position, track.landing_step[landings] = sample;
        ++landings;
      }
      if (bounces < kTrackBounces) track.bounce[bounces] = ball.position, track.bounce_step[bounces] = sample;
      ++bounces;
    }
    if (rising && 0.0f > ball.velocity.y) {
      track.crest = ball.position;
      track.crest_height = ball.position.y;
      rising = false;
    }
    if (!slowed && kSlowed_m2ps2 > ball.velocity.z * ball.velocity.z + ball.velocity.x * ball.velocity.x) {
      track.slowed = ball.position;
      slowed = true;
    }
  }
  ball = last;
}

void ContinueTrack(BallState& last, BallTrack& track, float dt, const BallConstants& tune, bool pit) {
  std::copy(track.sample + 1, track.sample + kTrackSteps, track.sample);
  const float fell_mps = last.velocity.y;
  Step(last, dt, tune, {.pit = pit});
  if (!track.closed && 0.0f > track.bounce[0].y && kNewBounceFall_mps > fell_mps && last.velocity.y > 0.0f) {
    track.landing[0] = track.bounce[0] = last.position;
    track.has_landing = last.position.y >= 0.0f;
    track.landing_step[0] = track.bounce_step[0] = kTrackSteps;
  }
  track.sample[kLastSample] = SampleOf(last);
}

}  // namespace pes::ball_flight
