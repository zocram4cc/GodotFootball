// 0x140581D40.
#include <cmath>

#include "meeting.hpp"

namespace pes::ball_meeting {

namespace {

constexpr uint32_t kPlayers = 22, kTeam = 11;
constexpr uint32_t kShotKinds = 0x8012;  // kinds 1, 4 and 15
constexpr int kNoteOfEvent = 6, kKindLater = 3;
constexpr uint32_t kFirstRestrictedMotion = 1363, kRestrictedMotions = 3;

bool IsShotKind(int kind) { return uint32_t(kind) <= 15 && (kShotKinds >> kind & 1); }

// Degrees of the way from `from` to `to` on the ground, 0 when they are one place.
float Bearing(Match& m, const Vec3& from, const Vec3& to) {
  constexpr float kTurn = 6.2831854820251465f, kDegrees = 57.2957763671875f;
  if (to.z == from.z && to.x == from.x) return 0.0f;
  float radians = m.Atan2(to.x - from.x, to.z - from.z);
  if (0.0f > radians) radians += kTurn;
  return radians * kDegrees;
}

class Meeting {
 public:
  Meeting(Match& m, const Numbers& n, const Asked& a, Touch& touch, Found& found, const Answer& out, const Vec3& ball)
      : m_(m), n_(n), a_(a), touch_(touch), found_(found), out_(out), ball_(ball) {}

  float to_target_deg = 0;  // the bearing from the target to the ball

  int32_t After() const { return int32_t(a_.tick - a_.start_tick); }

  // A later tick is where he gets to it.
  bool LaterAt(int32_t ticks) {
    out_.at_tick = ticks;
    out_.after = After();
    out_.later = 1;
    const uint32_t half = m_.SecondOfTicks() >> 1;
    if (out_.after > int32_t(half)) out_.touched = 1;
    return false;
  }

  void KeepWay() {
    out_.way[0] = found_.way[0];
    out_.way[1] = found_.way[1];
    out_.way[2] = found_.way[2];
  }

  // After the first two looks found something to use.
  bool Use(bool forced) {
    if (found_.in_ticks < 0 || team_value > 0) return false;
    out_.at_tick = After();
    KeepWay();
    if (found_.in_ticks > 0) {
      out_.later = 1;
      return false;
    }
    (forced ? out_.forced_now : out_.now) = 1;
    out_.later = 0;
    out_.at_tick = After();
    out_.touched = 1;
    return true;
  }

  // For a shot kind: whether the ball passes too awkwardly now, so that the later tick counts. 1 the later tick, -1 the answer is given, 0 go on.
  int Awkward(int kind, float facing_off_target, const Vec3& then, float path_deg) {
    if (kind == n_.long_kick_kind && !(std::fabs(then.x) <= m_.FieldHalfLength() - n_.by_their_line_m) &&
        m_.GoalHalfWidth() + n_.beside_goal_m > std::fabs(then.z)) {
      const int16_t half = int16_t(uint16_t(m_.SecondOfTicks() >> 1));
      if (After() < half) {
        out_.touched = 1;
        return -1;
      }
    }
    if (n_.facing_off_ball_deg >= facing_off_target && std::fabs(m_.AngleBetween(a_.facing, path_deg)) > n_.facing_off_path_deg) return 1;
    const float speed = m_.BallSpeedAt(a_.start_tick);
    if (m_.Line4C8DC0(n_.fast_ball_of_4C8DC0) >= speed) return 1;
    return m_.LastEventNote() == kNoteOfEvent ? 1 : 0;
  }

  int Shot(int kind) {
    const Vec3 then = m_.BallAt(a_.start_tick);
    const float path = Bearing(m_, then, ball_);
    const float off = std::fabs(m_.AngleBetween(a_.facing, to_target_deg));
    return Awkward(kind, off, then, path);
  }

  bool StaysAway(bool need_distance) {
    const uint32_t tick = a_.tick;
    const Vec3 &at = m_.Place(a_.man), &v = m_.Velocity(a_.man);
    const float now = float(int64_t(tick));
    float x = now * v.x + at.x, z = now * v.z + at.z;
    const Vec3& first = m_.BallAt(tick);
    x -= first.x;
    z -= first.z;
    const float apart = z * z + x * x;
    const float next = float(int64_t(uint32_t(tick + 1)));
    float nx = next * v.x + at.x, nz = next * v.z + at.z;
    const Vec3& second = m_.BallAt(tick + 1);
    nz -= second.z;
    nx -= second.x;
    if (!(nz * nz + nx * nx >= apart)) return false;
    return !need_distance || apart > n_.stays_apart_m2;
  }

  // The last look, without anything forced.
  bool LastLook() {
    touch_.how = 0;
    touch_.forced = 0;
    if (a_.flags & 1) return false;
    if (m_.Find(touch_, found_)) {
      if (m_.Restricted1398(a_.man) && uint32_t(found_.motion_id - kFirstRestrictedMotion) >= kRestrictedMotions) return false;
      return Arrive();
    }
    const int32_t in = found_.in_ticks;
    if (in < 0) return false;
    if (m_.Restricted1398(a_.man) && uint32_t(found_.motion_id - kFirstRestrictedMotion) >= kRestrictedMotions) return false;
    const int kind = found_.kind;
    if (int32_t(uint32_t(in) + a_.start_tick) > team_value) {
      if (kind == 0) return LaterAt(in);
      if (out_.later && IsShotKind(kind)) {
        const int verdict = Shot(kind);
        if (verdict < 0) return false;
        if (verdict > 0) {
          out_.at_tick = found_.in_ticks;
          out_.after = After();
          out_.later = 1;
          return false;
        }
      }
    } else if (kind == 0) {
      return Arrive();
    }
    if (kind == kKindLater) {
      if (int32_t(a_.tick) <= int32_t(m_.SecondOfTicks())) return false;
      if (StaysAway(true)) out_.touched = 1;
      return false;
    }
    if (kind != 2 && kind != 4 && kind != 10) return false;
    if (int32_t(a_.tick) <= int32_t(m_.SecondOfTicks())) return false;
    if (found_.in_ticks <= int32_t(m_.SecondOfTicks() >> 2)) return false;
    const float his = m_.Kmh();
    const float balls = m_.ToKmh(m_.BallSpeedAt(a_.tick));
    if (!(balls > his)) return false;
    if (StaysAway(false)) out_.touched = 1;
    return false;
  }

  // The last look found it: at once, or after all not.
  bool Arrive() {
    if (found_.in_ticks < 0 || team_value > 0) return false;
    out_.at_tick = After();
    KeepWay();
    if (found_.in_ticks > 1) {
      out_.later = 1;
      return false;
    }
    out_.later = 0;
    out_.now = 0;
    out_.at_tick = After();
    out_.after = After();
    bool counts = a_.how != 0 || a_.no_target != 0;
    if (!counts && ball_.y > n_.high_ball_m && n_.facing_ball_deg > std::fabs(m_.AngleBetween(a_.facing, to_target_deg))) {
      const float dx = a_.target.x - ball_.x, dz = a_.target.z - ball_.z;
      counts = n_.at_target_m2 > dz * dz + dx * dx;
    }
    if (!counts) {
      const bool straight = found_.way[0] == 0 && found_.way[1] == 0 && found_.way[2] == 1;
      counts = straight || found_.way[2] == 2 || found_.marked != 0;
    }
    if (counts) out_.touched = 1;
    return true;
  }

  int team_value = 0;

 private:
  Match& m_;
  const Numbers& n_;
  const Asked& a_;
  Touch& touch_;
  Found& found_;
  const Answer& out_;
  const Vec3& ball_;
};

}  // namespace

bool MeetsTheBall(Match& m, const Numbers& n, const Asked& a, Touch& touch, Found& found, const Answer& out) {
  const Vec3& ball = m.BallAt(a.tick);
  const Vec3& velocity = m.Velocity(a.man);
  if (&touch.ball != &ball) touch.ball = ball;
  touch.tick = uint16_t(a.tick);
  if (&touch.target != &a.target) touch.target = a.target;
  touch.how = a.how;
  touch.forced = 0;
  touch.flag_79 = (a.flags >> 3) & 1;
  const float heading = a.facing;
  touch.heading = heading;
  if (0.0f > heading) touch.heading = heading + 360.0f;
  else if (!(heading < 360.0f)) touch.heading = heading - 360.0f;
  if (&touch.velocity != &velocity) touch.velocity = velocity;
  touch.since = uint16_t(a.start_tick);
  found.in_ticks = 0;

  const int side = a.man >= kTeam && a.man < kPlayers ? 1 : 0;
  Meeting meeting(m, n, a, touch, found, out, ball);
  meeting.team_value = m.TeamValue6A4(side, a.man < kPlayers ? a.man % kTeam : 0);
  meeting.to_target_deg = Bearing(m, a.target, ball);
  const float reach = m.OtherSideReach(side);
  const float mine = std::sqrt(a.man < kPlayers ? m.RankedSquared(int32_t(a.man)) : 0.0f);
  const int32_t theirs = m.OtherSideMan(side);
  const float their_squared = uint32_t(theirs) < kPlayers ? m.RankedSquared(theirs) : 0.0f;

  // A ball not too fast, which he gets to in time: look with a touch forced.
  const float at_tick = m.BallSpeedAt(a.tick);
  const float ticks = m.TicksPerSecond();
  bool first = n.slow_ball_kmh > ticks * 60.0f * 60.0f / 1000.0f * at_tick;
  if (first) {
    const float soon = m.TicksPerSecond() * n.soon_seconds;
    const float tick = float(int32_t(a.tick));
    if (!(reach > soon + tick)) first = std::sqrt(their_squared) > mine && reach > tick;
  }
  if (first && !(a.flags & 4)) {
    touch.how = 0;
    touch.forced = 1;
    if (m.Find(touch, found)) return meeting.Use(true);
    const int kind = found.kind;
    const int32_t in = found.in_ticks;
    if (kind == 0) {
      if (in == 0) return meeting.Use(true);
      if (in > 0) return meeting.LaterAt(in);
    } else if (in > 0 && IsShotKind(kind)) {
      const int verdict = meeting.Shot(kind);
      if (verdict < 0) return false;
      if (verdict > 0) return meeting.LaterAt(found.in_ticks);
    }
  }

  // The touch asked for.
  if (a.how != 0 && !(a.flags & 2)) {
    touch.how = a.how;
    touch.forced = 0;
    if (m.Find(touch, found)) return meeting.Use(false);
    const int kind = found.kind;
    const int32_t in = found.in_ticks;
    if (kind == 0) {
      if (in == 0) return meeting.Use(false);
      if (in > 0) return meeting.LaterAt(in);
    } else if (in > 0 && IsShotKind(kind)) {
      const int verdict = meeting.Shot(kind);
      if (verdict < 0) return false;
      if (verdict > 0) return meeting.LaterAt(found.in_ticks);
    }
  }
  return meeting.LastLook();
}

}  // namespace pes::ball_meeting
