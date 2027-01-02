// Where the runner goes: on from where he stands, turned a little off straight ahead, to one side; and when a runner stops.
#include <cmath>

#include "diagonal.hpp"
#include "numbers.hpp"

namespace pes::diagonal_run {

using N = Numbers;

// He is close to the ball's x, well to its side, and level with it the way his side attacks: the run that goes past the man with the ball.
bool ByTheBall(Match& m, uint32_t man) {
  Inside in(m, Rule::kByTheBall);
  const Vec3 body = m.Body(man), ball = m.BallPlace();
  if (std::fabs(body.x - ball.x) > N::kByBallX) return false;
  if (N::kByBallZ > std::fabs(body.z - ball.z)) return false;
  const int group = GroupOf(int(man));
  const uint8_t direction = m.Direction(group);
  if (m.Ahead(ball.x, body.x, direction, 1.0f)) return false;
  if (std::fabs(body.z - ball.z) > N::kWellAsideZ && m.Ahead(ball.x, body.x, direction, 0.0f)) return false;
  if (m.Ahead(ball.x, body.x, direction, 0.0f)) {
    const float forward = m.Forward_deg(group);
    const float going = m.MovingTo_deg(man, N::kAhead / m.FramesPerSecond());
    const Vec3 v = m.VelocityAhead(man);
    const float top = m.Pace(N::kTopSpeed);
    if (N::kForwardCone75 > std::fabs(m.Turn_deg(forward, going)) && m.Root(v.y * v.y + v.x * v.x + v.z * v.z) > top * N::kShareOfTop)
      return false;
  }
  const float wide = std::fabs(m.Body(man).z);
  return !(wide > m.ThePitch().box_half_width && wide > std::fabs(m.BallPlace().z));
}

// +1 or -1. With everybody wide: out wide by which half he is on, else by which side of the nearest called man, or of the man with the ball, he
// is. Otherwise against the way the man with the ball is heading.
float SideToRunTo(Match& m, const Weights& weights, uint32_t man) {
  Inside in(m, Rule::kSide);
  const int group = GroupOf(int(man));
  const float direction = float(int8_t(m.Direction(group)));
  uint32_t holder = m.ManWithBall();
  if (holder > 21) {
    holder = m.AnalysisHolder();
    if (holder > 21) holder = m.TeamsMan(group);
    if (holder > 21) return 0.0f;
  }
  if (m.EverybodyWide(group)) {
    const float z = m.Body(man).z;
    if (std::fabs(z) > m.ThePitch().box_half_width) return 0.0f > z ? -direction : direction;
    uint32_t called = 0;
    if (m.CalledNear(man, group, called)) return 0.0f > m.Body(man).z - m.Body(called).z ? direction : -direction;
    const float off = m.Body(man).z - m.Body(holder).z;
    if (std::fabs(off) > weights.turn_full * N::kHalfOfGap) return 0.0f > off ? direction : -direction;
    return 0.0f > off ? -direction : direction;
  }
  static_cast<void>(m.BearingToTarget_deg(holder));
  const float box_depth = m.ThePitch().box_depth_x;
  float heading;
  if (m.SideHasBallValue(group) != 0 && std::fabs(m.Body(holder).z) > N::kFromMiddle &&
      direction * m.Body(holder).x > box_depth - N::kBoxDepth) {
    heading = m.OwnBearing(int(direction), holder);
  } else if (m.Running(holder) > 1 && m.ManWithBall() <= 21) {
    heading = m.BearingToTarget_deg(holder);
  } else {
    heading = m.BearingByAnalysis(int(direction), holder) + 180.0f;
    if (0.0f > heading) {
      heading += 360.0f;
    } else if (heading >= 360.0f) {
      heading += -360.0f;
    }
  }
  const float sign = 0.0f > m.Turn_deg(m.Forward_deg(group), heading) ? -1.0f : 1.0f;
  return m.AdjustSide(man, sign * -1.0f);
}

void WhereTo(Match& m, Vec3& to, const Weights& weights, uint32_t man, const Vec3& from, float side) {
  Inside in(m, Rule::kWhereTo);
  const int group = GroupOf(int(man));
  const uint8_t direction = m.Direction(group);
  const float line = m.LineAt44(group < 2 ? group ^ 1 : 0);  // the other side's
  const Vec3 body = m.Body(man);

  // The turn shrinks from all of it level with their line to none ten metres short of it.
  float room;
  if (m.Ahead(line, body.x, direction, N::kLineMargin)) {
    room = 1.0f;
  } else {
    const float short_of = std::fabs(line - body.x);
    if (N::kAtLine >= short_of) {
      room = 1.0f;
    } else if (short_of >= N::kFarFromLine) {
      room = 0.0f;
    } else {
      room = (short_of - N::kFarFromLine) * N::kLineSlope;
    }
  }
  const float turn = side * N::kTurnByRoom * room + side * N::kTurnAlways;
  const float inward = side * -1.0f * float(int8_t(direction));
  const float wide = (body.z - m.BallPlace().z) * inward;
  float far;
  if (weights.turn_none >= wide) {
    far = 0.0f;
  } else if (wide >= weights.turn_full) {
    far = 1.0f;
  } else {
    far = (wide - weights.turn_none) / (weights.turn_full - weights.turn_none);
  }
  const float forward = m.Forward_deg(group);
  const float turned = forward + turn;
  to = Vec3{0.0f, 0.0f, 0.0f};
  float bearing = (forward - turned) * (far * N::kPercent) / N::kPercent + turned;
  to = from;
  if (0.0f > bearing) {
    bearing += 360.0f;
  } else if (bearing >= 360.0f) {
    bearing -= 360.0f;
  }
  m.Move(to, bearing, N::kPointFar);
  // Cut at their line, then kept 5 to 12 metres across from where he stands.
  float part = 0.0f;
  if (m.CrossLine(body, to, line, part)) {
    const Vec3 way{to.x - body.x, to.y - body.y, to.z - body.z};
    to = Vec3{body.x + way.x * part, body.y + way.y * part, body.z + way.z * part};
  } else {
    to = Vec3{line, 0.0f, m.Body(man).z};
  }
  const float his = m.Body(man).z;
  if (N::kLeastAcross > std::fabs(his - to.z)) to.z = (0.0f > to.z - his ? -1.0f : 1.0f) * N::kLeastAcross + his;
  if (std::fabs(his - to.z) > N::kMostAcross) to.z = (0.0f > to.z - his ? -1.0f : 1.0f) * N::kMostAcross + his;
  const int slot = SlotOf(man);
  if (m.State(group, slot) == N::kDiagonal) {  // already on it: going on across the ball, he bends back over two seconds
    const float off = his - m.BallPlace().z;
    const float towards = 0.0f > off ? -1.0f : 1.0f;
    if (towards == inward) {
      const float since = float(m.FramesInAction(group, slot));
      const float none = float(uint32_t(int64_t(m.FramesPerSecond() * N::kComesBack_s + 0.5f)));
      const float keeps = float(uint32_t(int64_t(m.FramesPerSecond() * N::kKeepsGoing_s + 0.5f)));
      float back = 1.0f;
      if (keeps >= since) {
        back = 0.0f;
      } else if (!(since >= none)) {
        back = (since - keeps) / (none - keeps);
      }
      to.z = (m.Body(man).z - to.z) * (back * N::kPercent) / N::kPercent + to.z;
      const float ball_z = m.BallPlace().z;
      if (N::kLeastAcross > std::fabs(to.z - ball_z)) to.z = inward * N::kLeastAcross + ball_z;
    }
  }
  m.KeepOnPitch(to);
}

}  // namespace pes::diagonal_run
namespace pes::diagonal_run {

// Where the movement is told he goes: the point the first search noted, for a man a search picked; else nowhere.
Vec3 NotedPoint(const Runners& runners, uint32_t man) {
  if (runners.found >> SlotOf(man) & 1) return runners.to;
  return Vec3{0.0f, 0.0f, 0.0f};
}

}  // namespace pes::diagonal_run
