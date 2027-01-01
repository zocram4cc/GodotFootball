#include <cmath>
#include <cstdint>

#include "to_play.hpp"

namespace pes::ball_to_play {

namespace {
constexpr uint8_t kDoingLeftOut = 18;  // OPEN
constexpr int kEventThatWaits = 6, kHowFirst = 4, kHows = 2;  // OPEN
}  // namespace

bool HasTheBallToPlay(Match& m, const Numbers& n) {
  const uint32_t man = m.Passer();
  if (man >= kPlayers || m.Doing(man) == kDoingLeftOut) return false;
  if (m.SquaredToBall(man) > n.near_m2) return false;
  if (m.BallHeight() > n.low_m) return false;

  // A ball going off his direction must be slow, or no faster than he is.
  if (!(m.DirectionOffBall(man) <= n.direction_off_deg)) {
    const float ball = m.BallKmh();
    const float his = m.HisKmh(man);
    if (ball > n.slow_kmh && ball > his) return false;
  }

  const BallEvent event = m.LastEvent();
  if (event.kind != kEventThatWaits) return true;
  const int32_t ago = int32_t(m.Tick() - uint32_t(event.at_tick));
  const int32_t since = int32_t(uint32_t(std::fabs(float(ago))));
  if (since >= int32_t(int64_t(m.TicksPerSecond() * n.seconds_after_event + 0.5f))) return true;
  return uint32_t(event.how - kHowFirst) >= uint32_t(kHows);
}

}  // namespace pes::ball_to_play
