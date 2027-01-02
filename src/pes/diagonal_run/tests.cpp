// What a man is asked before his run is worth anything.
#include <cmath>

#include "diagonal.hpp"
#include "numbers.hpp"

namespace pes::diagonal_run {

using N = Numbers;

namespace {
float Square(float v) { return v * v; }
float Level(float dz, float dx) { return Square(dz) + Square(dx); }
}  // namespace

// He is running there already, or the way there is no use to him.
bool AlreadyThere(Match& m, uint32_t man) {
  Inside in(m, Rule::kAlreadyThere);
  if (m.StateNow(SlotOf(man)) > 1) return false;
  const float forward = m.HandedForward_deg();
  if (ByTheBall(m, man)) {
    const float going = m.MovingTo_deg(man, N::kAhead / m.FramesPerSecond());
    const Vec3 v = m.VelocityAhead(man);
    const float fast = N::kFastDistance / (m.FramesPerSecond() * N::kFastPerFrame);
    if (N::kAheadCone > std::fabs(m.Turn_deg(forward, going)) && m.Root(v.z * v.z + v.x * v.x) > fast) return true;
    const uint32_t holder = Holder(m);
    if (holder <= 21) {
      const float ahead = N::kAhead / m.FramesPerSecond();
      const float holder_going = m.MovingTo_deg(holder, ahead);
      static_cast<void>(m.VelocityAhead(holder));
      static_cast<void>(m.FramesPerSecond());
      if (std::fabs(m.Turn_deg(holder_going, forward)) > N::kHolderTurnedAway) {
        const Vec3 body = m.Body(man), ball = m.BallPlace();
        const float dx = std::fabs(body.x - ball.x);
        if (N::kBesideBallX > dx) {
          const float dz = std::fabs(body.z - ball.z);
          if (dz > N::kBesideBallZ && N::kBesideBallZMost > dz) return true;
        }
      }
    }
  }
  const Vec3 body = m.Body(man), ball = m.BallPlace();
  if (N::kTooNearSquared > Level(body.z - ball.z, body.x - ball.x)) return false;
  if (m.Running(man) <= 1) return false;
  if (N::kBoundaryRoom > m.Room(man)) return false;
  if (m.Grade(man) < N::kLeastGrade) return false;
  const float to_target = m.BearingToTarget_deg(man);
  if (std::fabs(m.Turn_deg(to_target, forward)) > N::kStartCone) return false;
  const float to_ball = m.BearingFrom_deg(man, m.BallPlace());
  if (N::kBallCone > std::fabs(m.Turn_deg(to_target, to_ball))) return false;
  return !m.Probe(man, to_target, N::kProbeLength, N::kProbeWidth, 0, 1);
}

// The man with the ball could give it to him: he has it, and near the end line the right foot and side, and faces forward.
bool CanBeServed(Match& m, uint32_t man) {
  Inside in(m, Rule::kCanBeServed);
  if (m.SideHasBallValue(m.Side()) <= 0) return false;
  const Pitch& pitch = m.ThePitch();
  const float box_wide = pitch.box_half_width, box_deep = pitch.box_depth_x;
  const uint8_t direction = m.HandedDirection();
  uint32_t holder = m.ManWithBall();
  const bool has_ball = m.SideHasBallValue(m.Side()) != 0;
  if (holder > 21 && has_ball) holder = m.TeamsMan(m.Side());
  const Vec3 ball = m.BallPlace();
  if (std::fabs(ball.z) > box_wide) {
    const float forward_x = float(int8_t(direction));
    if (forward_x * ball.x > box_deep - N::kByLine) {
      const uint8_t foot = m.Foot(holder);  // OPEN which byte of the man's data: taken for his better foot (INF)
      if (forward_x * ball.z > 0.0f) {
        if (foot == 0) return false;
      } else if (foot == 1) {
        return false;
      }
    }
  }
  const float his_z = m.Body(man).z, holder_z = m.Body(holder).z;
  const float middle = 0.0f > 0.0f - holder_z ? -1.0f : 1.0f;
  const float his = 0.0f > his_z - holder_z ? -1.0f : 1.0f;
  if (middle != his) return false;
  return !(std::fabs(m.Turn_deg(m.HandedForward_deg(), m.Facing_deg(holder))) > N::kHolderCone);
}

// His role makes him one of the runners; any other man must be nearer the touch line than the ball is, past the box, with an open lane.
bool InsideOfTheBall(Match& m, uint32_t man) {
  Inside in(m, Rule::kInside);
  const int side = m.Side();
  const uint32_t role = uint32_t(m.Role(side, SlotOf(man)));  // unsigned, as PES's jump takes it
  if (role <= 9 && (N::kRolesAlwaysGood >> role & 1)) return true;
  if (!m.CalledAtAll(man)) return true;
  const float his = std::fabs(m.Body(man).z);
  const Vec3 ball = m.BallPlace();
  if (std::fabs(ball.z) > his) return true;
  const Pitch& pitch = m.ThePitch();
  if (pitch.box_half_width > his) return true;
  if (!(his > pitch.half_width - N::kNearSideLine)) return false;
  return m.Lane(man, ball, m.Forward_deg(side), N::kLaneReach, N::kLaneWidth);
}

// The ball is wide and deep with a man who can cross it: slow enough or good enough, and facing inward and not forward.
bool CrossComing(Match& m) {
  Inside in(m, Rule::kCross);
  const Pitch& pitch = m.ThePitch();
  const Vec3 ball = m.BallPlace();
  if (pitch.box_half_width > std::fabs(ball.z)) return false;
  if (pitch.box_depth_x - 10.0f > float(int8_t(m.HandedDirection())) * ball.x) return false;
  const uint32_t holder = m.ManWithBall();
  if (holder > 21) return false;
  const Vec3 v = m.VelocityAhead(holder);
  const float speed = v.z * v.z + v.x * v.x;
  const float slow = N::kSlowTop / (m.FramesPerSecond() * N::kPerHour);
  if (speed < slow * slow) {
    const float standing = m.Speed(N::kStandingSpeed);
    if (standing * standing > speed) return false;
    if (m.Grade(holder) < N::kGoodGrade) return false;
  }
  const float inward = m.BallPlace().z > 0.0f ? 180.0f : 0.0f;
  const float going = m.MovingTo_deg(holder, N::kAhead / m.FramesPerSecond());
  if (std::fabs(m.Turn_deg(inward, going)) > N::kInwardCone) return false;
  const float facing = m.Facing_deg(holder);
  if (std::fabs(m.Turn_deg(inward, facing)) > N::kInwardCone) return false;
  const float forward = m.HandedForward_deg();
  if (std::fabs(m.Turn_deg(forward, going)) > N::kForwardCone) return false;
  return !(std::fabs(m.Turn_deg(forward, facing)) > N::kForwardCone);
}

// Two or more of the side are already in the lane beyond him, towards the mate.
bool Crowded(Match& m, uint32_t man) {
  Inside in(m, Rule::kCrowded);
  const int mate = m.Mate(m.Side());
  if (uint32_t(mate) > 21) return false;
  const float measure = m.MeasureFrom(man, mate);
  if (N::kMateNotBeside > measure) return false;
  if (measure > N::kMateNotAway) return false;
  if (m.Beyond(man, N::kMateMargin)) return false;
  if (m.TeamState() < N::kMateState) return false;  // OPEN what it counts
  const float his_z = m.Body(man).z, mate_z = m.Body(uint32_t(mate)).z;
  if (std::fabs(his_z) > std::fabs(mate_z)) return false;
  const float towards = 0.0f > mate_z - his_z ? -1.0f : 1.0f;
  int count = 0;
  for (int k = 0; k < 11; ++k) {
    const uint32_t other = uint32_t(m.Side() * 11 + k);
    if (other > 21 || !m.OnThePitch(other) || other == man || other == uint32_t(mate)) continue;
    if (m.RoleNow(k) == N::kGoalkeeperRole) continue;
    const float z = m.Body(other).z;
    const float way = 0.0f > z - m.Body(man).z ? -1.0f : 1.0f;
    if (way != towards) continue;
    if (std::fabs(m.Body(man).x - m.Body(other).x) > N::kSameLane) continue;
    ++count;
  }
  return count >= N::kCrowd;
}

// The man with the ball would see the run: he is far from nobody, the man is in front, or where the holder is going; a poor or quick holder does
// not.
bool Seen(Match& m, uint32_t man) {
  Inside in(m, Rule::kSeen);
  uint32_t holder = m.ManWithBall();
  const bool has_ball = m.SideHasBall(m.Side());
  if (holder > 21) {
    if (has_ball) holder = m.TeamsMan(m.Side());
    if (holder > 21) return true;
  }
  const float forward = m.HandedForward_deg();
  if (m.MeasureFrom(man, int(holder)) > N::kTooFarSquared) return true;
  const float to_him = m.BearingTable(holder, man);
  if (N::kInFront >= std::fabs(m.Turn_deg(forward, to_him))) return true;
  static_cast<void>(m.MovingTo_deg(holder, N::kAhead / m.FramesPerSecond()));
  const float going = m.BearingToTarget_deg(holder);
  if (std::fabs(m.Turn_deg(going, to_him)) > N::kAtHisBall && N::kTurnedFromIt > std::fabs(m.Turn_deg(forward, going))) return false;
  if (m.Grade(holder) >= N::kGoodGrade) return true;
  const Vec3 v = m.VelocityAhead(holder);
  const float slow = m.Speed(N::kSlowHolder);
  return !(slow * slow > v.z * v.z + v.x * v.x);
}

// A pass could reach him: he is not in the ball's way, and neither of three lanes from the man on the ball to him is blocked.
bool WayOpen(Match& m, uint32_t man) {
  Inside in(m, Rule::kOpen);
  if (!m.Listening(man)) return true;
  const Weights& weights = m.TheWeights();
  Vec3 soon = m.BallPlaceSoon();
  const Vec3 at = m.Body(man);
  const float inner = weights.nearest + weights.reach;
  if (inner * inner > Level(soon.z - at.z, soon.x - at.x)) {
    float travel = m.BallTravel_deg();
    const float back = -weights.apex_short;
    travel = 0.0f > travel ? travel + 360.0f : travel >= 360.0f ? travel - 360.0f : travel;
    m.Move(soon, travel, back);
    float off = travel - m.BearingOfPoint(soon, at);
    if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
    if (weights.cone > std::fabs(off)) return true;
  }
  float bearing = 0.0f;
  if (at.z != soon.z || at.x != soon.x) {
    bearing = m.Arctangent(at.x - soon.x, at.z - soon.z);
    if (0.0f > bearing) bearing += 6.28318548f;
    bearing *= 57.2957764f;
  }
  const int side = m.Side();
  const float forward = m.Forward_deg(side);
  if (std::fabs(m.Turn_deg(forward, bearing)) > N::kBackTowards) return true;
  const uint32_t holder = Holder(m);
  if (holder > 21) return false;
  const Vec3 from = m.Body(holder);
  const float to_him = m.BearingFrom_deg(holder, at);
  const float distance = m.Root(Square(from.z - at.z) + Square(from.x - at.x));
  const float width = distance > N::kNearHolder ? N::kNearHolder : 0.0f > distance ? 0.0f : distance;
  const int other = OtherSide(side);
  if (m.Blocked(other, from, to_him, N::kLane1Length, width)) return false;
  if (m.Blocked(other, from, to_him, N::kLane2Length, N::kLane2Width)) return false;
  const float going =
      m.Running(holder) > 1 ? m.BearingToTarget_deg(holder) : m.MovingTo_deg(holder, N::kAhead / m.FramesPerSecond());
  if (!(N::kHolderAhead > std::fabs(m.Turn_deg(forward, going))) && !(std::fabs(m.Turn_deg(to_him, going)) > N::kHolderAtHim)) return true;
  return !m.Blocked(other, from, forward, N::kLane3Length, N::kLane3Width);
}

// A second-line runner turns diagonal: a poor one, standing about, wide with no man near, near the ball and facing forward.
bool MayLeaveSecondLine(Match& m, uint32_t man) {
  Inside in(m, Rule::kLeaveSecondLine);
  const int slot = SlotOf(man);
  if (m.StateNow(slot) != N::kSecondLine) return false;
  if (m.Concept(m.Side(), slot) != N::kNoConcept) return false;
  if (m.Busy(man)) return false;
  if (m.Grade(man) >= 2) return false;
  const float pace = N::kPaceDistance / (m.FramesPerSecond() * N::kPaceScale);
  const Vec3 v = m.VelocityAhead(man);
  if (m.Root(v.y * v.y + v.x * v.x + v.z * v.z) > pace * N::kPaceShare) return false;
  const Vec3 at = m.Body(man);
  const float wide = std::fabs(at.z);
  const Pitch& pitch = m.ThePitch();
  if (pitch.unknown_14 > wide && m.NearestOpponent(man, OtherSide(m.Side())) > N::kMarkerFar) return false;
  const Vec3 ball = m.BallPlace();
  if (wide > pitch.box_half_width && wide > std::fabs(ball.z)) return false;
  if (Level(at.z - ball.z, at.x - ball.x) > N::kNearBallSquared) return false;
  if (!(m.Room(man) > N::kBoundaryLeft)) return true;
  const float going = m.MovingTo_deg(man, N::kAhead / m.FramesPerSecond());
  return !(std::fabs(m.Turn_deg(going, m.Forward_deg(m.Side()))) > N::kFacingForward);
}

}  // namespace pes::diagonal_run
