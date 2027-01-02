#include "contact.hpp"

#include <algorithm>

#include "../angles.hpp"

namespace pes::kick_contact {
namespace {

using ball_flight::kBallRadius_m;
constexpr const Numbers& n = kPes;
constexpr Vec3 kAhead = {0, 0, 1};

// The spin a point of the ball's surface at `normal` has when it is dragged along so fast.
Vec3 SpinFromSlip(const Vec3& slip, const Vec3& normal) { return Cross(slip, normal) / kBallRadius_m * n.spin_per_slip; }

Vec3 AsKickerSees(const Vec3& spin_radPerS) {
  return {spin_radPerS.x / kFullTurn_rad, spin_radPerS.y / kFullTurn_rad * -1, spin_radPerS.z / kFullTurn_rad * -1};
}
Vec3 FromKickersView(const Vec3& turns_a_second) {
  return {turns_a_second.x * kFullTurn_rad, turns_a_second.y * -1 * kFullTurn_rad, turns_a_second.z * -1 * kFullTurn_rad};
}

// How his foot goes for the kick he means, and the spin about the ball's way, which no foot gives: PES keeps it.
struct Foot {
  Vec3 velocity, spin_along;
};
Foot FootFor(const Movement& meant, const Stray& stray) {
  const Vec3 way = Unit(meant.velocity);
  const Vec3 spin = Turned(TurnBetween(kAhead, way), FromKickersView(meant.spin));
  const Vec3 spin_along = way * Dot(way, spin);
  const Vec3 velocity = Cross(way, spin - spin_along) * kBallRadius_m * n.slip + meant.velocity;
  const float bearing = Wrapped(stray.turn + Wrapped(BearingOf(velocity)));
  const float elevation = ArcTangent(velocity.y, std::sqrt(velocity.x * velocity.x + velocity.z * velocity.z)) * kDegreesPerRadian + stray.lift;
  return {WayOf(bearing, elevation, Length(velocity) * stray.speed), spin_along};
}

// The line from where he hits the ball through its middle; `meant` if he misses the ball.
Vec3 LineThroughMiddle(const Vec3& foot, const Vec3& meant, const Place& place) {
  const Vec3 way = Unit(foot);
  const Quaternion to_level = TurnBetween(way, Unit({way.x, 0, way.z}));
  const Vec3 from_foot = TurnedAboutUpright(Turned(to_level, meant), Wrapped(Wrapped(BearingOf(foot)) * -1));
  float side = from_foot.x + place.side, height = -from_foot.y + place.height;
  const float depth = place.depth + 0.0f;
  if (const float squared = height * height + side * side + depth * depth; squared > 1) {
    const float length = std::sqrt(squared);
    side = side / length, height = height / length;
  }
  const float rest = 1 - side * side - height * height;
  if (!(rest >= 0)) return meant;
  return Turned(Reversed(to_level), TurnedAboutUpright({side, -height, std::sqrt(rest)}, BearingOf(foot)));
}

// The rows and columns of OffCentre::sideways.
int Pace(const Situation& situation) {
  if (!situation.on_the_run) return 0;
  return situation.running >= n.off_centre.runs_fast_from ? 2 : 1;
}
int WayOfBall(const Situation& situation) {
  constexpr int kAheadOfHim = 0, kAcross = 1, kBehind = 2;
  const int step = int(situation.direction);
  int way = kAheadOfHim;
  if ((step >= 0 && step <= 3) || (step >= 14 && step <= 17)) way = kBehind;
  else if (step == 4 || step == 5 || step == 12 || step == 13) way = kAcross;
  return situation.part == kick::Part::kFalling ? std::min(way + 1, kBehind) : way;
}

}  // namespace

Vec3 SpinOfKick(const Vec3& in_space, float bearing) { return AsKickerSees(TurnedAboutUpright(in_space, Wrapped(Wrapped(bearing) * -1))); }

Movement Rebound(const Movement& ball, const Surface& surface) {
  const float push = Dot(surface.velocity, surface.push_normal);
  const float pushes = push <= 0 ? 0 : 1;
  Vec3 moving = ball.velocity;
  if (push <= 0) {
    const Vec3 against = ball.velocity - surface.velocity;
    if (Dot(against, surface.normal) < 0) moving = against;
  }
  const Vec3 into = surface.normal * Dot(surface.normal, moving);
  const Vec3 after = (moving - into) * surface.along - into * surface.back;
  const Vec3 pushed = surface.push_normal * push * pushes;
  const Vec3 body_slip = (surface.velocity - pushed) * pushes;

  const Vec3 spin_of_body = SpinFromSlip(body_slip, surface.push_normal) * surface.body;
  const Vec3 spin_of_ball = Cross(surface.normal, after) / kBallRadius_m * n.spin_per_slip / std::max(1.0f, surface.body);  // PES's maxss: a NaN body divides by 1
  return {pushed * surface.body + after, ball.spin * surface.spin + (spin_of_ball + spin_of_body)};
}

Movement ReboundOffFoot(const Movement& ball, const Vec3& normal) {
  return Rebound(ball, {.push_normal = normal, .normal = normal, .velocity = {0, 0, 0}, .along = n.rebound.along, .back = n.rebound.back, .body = n.rebound.body, .spin = n.rebound.spin});
}

Movement Strike(const Movement& meant, const Stray& stray) {
  const Foot foot = FootFor(meant, stray);
  const Vec3 line = LineThroughMiddle(foot.velocity, Unit(meant.velocity), stray.place);
  const Vec3 way = Unit(foot.velocity), velocity = way * Dot(way, foot.velocity);
  Movement ball;
  ball.velocity = line * Dot(line, velocity);
  const Vec3 spin = SpinFromSlip(velocity - ball.velocity, line) + foot.spin_along;
  ball.spin = AsKickerSees(Turned(TurnBetween(line, kAhead), spin));

  const float most = std::max(n.spin_most_least, Length(meant.spin) + n.spin_most_over_meant);  // PES's maxss: a NaN gives the least
  const float squared = Dot(ball.spin, ball.spin);
  if (squared > most * most) {  // PES takes the speed down with the spin
    const float part = most / std::sqrt(squared);
    ball.spin = ball.spin * part, ball.velocity = ball.velocity * part;
  }
  return ball;
}

Miss MostOffCentre(const Situation& situation) {
  const auto& by = n.off_centre;
  const int swing = situation.swing == kick::Swing::kMiddle ? 1 : situation.swing == kick::Swing::kLong ? 2 : 0;
  const int way = WayOfBall(situation);
  const float air = Rise(situation.ball_hop, by.in_the_air);
  const auto& height = way == 0 ? by.ahead : way == 1 ? by.across : by.behind[swing];

  const float fast = Rise(situation.ball_speed, by.ball_fast) * by.for_fast_ball + 1;
  const float high = Rise(float(situation.height_band), by.high_band) * by.for_high_ball + 1;
  return {.side = high * fast * by.sideways[Pace(situation)][swing][way],
          .height = ((high - 1) * air + 1) * ((fast - 1) * air + 1) * (air * height.in_the_air + height.on_the_ground)};
}

}  // namespace pes::kick_contact
