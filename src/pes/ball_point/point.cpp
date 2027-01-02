// 0x140639100. With a man on the ball: a point ahead of the ball along the way it is going to go, the further off this man is the further ahead.
// With a free ball, and only when `looks`: the ball, or the kept point, whichever the ball is coming closer to.
#include <cmath>

#include "../angles.hpp"
#include "numbers.hpp"
#include "point.hpp"

namespace pes::ball_point {

void PointForTheBall(Match& match, Vec3& out, uint32_t man, bool looks, bool asks) {
  const Vec3 kept = match.KeptPoint();
  out = kept;
  const uint32_t carrier = match.ManOnTheBall();
  if (asks) {
    const bool played = match.BallWasPlayedThisTick();
    const uint32_t chosen = match.SidesManForTheBall();
    if ((chosen >= kPlayers || chosen != match.AnalysisMan()) && !played) out = match.Ball();
  }

  if (carrier < kPlayers) {
    const Vec3 ball = match.BallNow(), him = match.Position(man);
    const float dz = ball.z - him.z, dx = ball.x - him.x;
    const float away = std::sqrt(dz * dz + dx * dx);
    float far = 0.0f;
    if (kNumbers.near_m < away) far = away < kNumbers.far_m ? (away - kNumbers.near_m) * kNumbers.per_m : 1.0f;
    float lead = far * kNumbers.lead_more_s + kNumbers.lead_least_s;
    constexpr int kKindFour = 4;
    if (match.KindOfCarrier(carrier) == kKindFour) lead += kNumbers.lead_kind_s;
    float heading = match.BallBearing();
    if (match.IsAKick(carrier)) {
      const uint16_t contact = match.ContactFrame(carrier);
      if (contact != 0 && float(match.Frame(carrier)) > float(contact) * kNumbers.kick_struck_share) heading = match.KickBearing(carrier);
    }
    out = match.BallNow();
    const Vec3 speed = match.BallVelocity();
    const int64_t frames = int64_t(match.FpsAsFloat() * lead + 0.5f);
    const float length = std::sqrt(speed.y * speed.y + speed.x * speed.x + speed.z * speed.z) / match.FpsAsFloat() * float(frames);
    out = match.Stepped(out, Wrapped(heading), length);
    return;
  }

  if (!looks) return;
  if (man == match.SidesOtherMan() && match.TeamFlag()) return;
  const int first = int(int64_t(match.FpsAsFloat() * kNumbers.free_look_s + 0.5f));
  const Vec3 ahead = match.BallAhead(first), ball = match.Ball();
  const float ax = ahead.x - ball.x, az = ahead.z - ball.z;
  const int second = int(int64_t(match.FpsAsFloat() * kNumbers.free_look_s + 0.5f));
  const Vec3 again = match.BallAhead(second);
  if (asks) return;
  const float bx = again.x - kept.x, bz = again.z - kept.z;
  out = az * az + ax * ax <= bz * bz + bx * bx ? match.Ball() : kept;
}

}  // namespace pes::ball_point
