// The foot meets the ball.
#include <algorithm>
#include <cmath>

#include "../angles.hpp"
#include "../ball_flight/numbers.hpp"
#include "launch.hpp"

namespace pes::kick_launch {
namespace {

using kick::Direction;
using kick::Swing;
constexpr const Numbers& n = kPes;
constexpr float kMpsPerKmh = 0.277777791f;  // 0x1425C48A8

float DrawSide(Dice& dice) { return dice.Chance(50) ? -1.0f : 1.0f; }
float WithSignOf(float size, float of) { return size * (of < 0 ? -1.0f : 1.0f); }

// A miskick is hit close to the most he can miss by, to the side or in height, and the farther there the nearer to the middle the other way.
struct Pushed {
  float first, second;
};
Pushed DrawPushed(float first_most, float second_most, Dice& dice) {
  constexpr float kThousand = 1000;
  constexpr int kFifthAndNone = 201, kThousandAndNone = 1001;
  const float from = n.off_centre.miskick_from;
  const float first = (float(dice.Roll(kFifthAndNone)) / kThousand + from) * first_most;
  const float least = std::max(second_most * from, second_most - first);
  return {first, float(dice.Roll(kThousandAndNone)) / kThousand * (second_most - least) + least};
}
void PushAside(kick_contact::Place& place, kick_contact::Miss most, Dice& dice) {
  kick_contact::Miss miss;
  if (dice.Chance(50)) {
    const Pushed pushed = DrawPushed(most.side, most.height, dice);
    miss = {.side = pushed.first, .height = pushed.second};
  } else {
    const Pushed pushed = DrawPushed(most.height, most.side, dice);
    miss = {.side = pushed.second, .height = pushed.first};
  }
  place.side = WithSignOf(miss.side, place.side), place.height = WithSignOf(miss.height, place.height);
}

// The direction halfway between where the ball comes from and where it goes: there he holds his foot. More than 1 `of_coming`: turned to the ball.
Vec3 FootBetween(const Vec3& goes, const Vec3& comes, float of_coming) { return Unit(Unit(goes) + Unit(comes) * -of_coming); }

// How far to hold the foot against the ball for it to come off along `goes`.
float HeldAgainst(const Movement& ball, const Vec3& goes) {
  const float squarely = n.own.back_most;
  const auto beside = [&](float held) { return Signed(BearingOf(ReboundOffFoot(ball, FootBetween(goes, ball.velocity, held)).velocity) - BearingOf(goes)); };
  const float at_least = beside(1), at_most = beside(squarely);
  if (std::abs(at_least) < n.own.straight) return 1;
  if (std::abs(at_most) < n.own.straight) return squarely;
  if (std::abs(at_least - at_most) < n.own.straight) return 1;
  if (!(at_most * at_least <= 0)) return std::abs(at_most) <= std::abs(at_least) ? squarely : 1;
  constexpr float kPercent = 100;
  return Clamped(at_least / (at_least - at_most), 0, 1) * kPercent * (squarely - 1) / kPercent + 1;
}

bool GoesToOtherSide(float meant, float struck, float facing) {
  const float from_ahead = Signed(meant - Wrapped(facing)), struck_from_ahead = Signed(struck - Wrapped(facing));
  return struck_from_ahead * from_ahead < 0 && std::abs(from_ahead) > n.opposite_side && std::abs(struck_from_ahead) > n.opposite_side;
}

}  // namespace

Stray DrawStray(const Kick& kick, const Drawn& drawn, kick_contact::Miss most, float skill, Dice& dice) {
  constexpr float kThousand = 1000;
  constexpr int kThousandAndNone = 1001;
  const auto& by = n.off_centre;
  const float turned = Signed(drawn.course.bearing - kick.meant.bearing), risen = Signed(Wrapped(drawn.course.elevation) - Wrapped(kick.meant.elevation));
  Stray stray;
  stray.turn = DrawSide(dice) * by.foot * turned;
  stray.lift = DrawSide(dice) * by.foot * risen;
  stray.speed = drawn.course.speed / kick.meant.speed * by.speed + (1 - by.speed);

  const Vec3 on_ball = TurnedAboutUpright(TurnedAboutX({0, 0, 1}, Wrapped(risen * by.height)), Wrapped(turned * by.side));
  const float least = 1 - skill * by.skill;
  const float part = float(dice.Roll(kThousandAndNone)) * (1 - least) / kThousand + least;
  most = {most.side * part, most.height * part};
  stray.place = {Clamped(on_ball.x, -most.side, most.side), Clamped(on_ball.y, -most.height, most.height), 0};
  if (drawn.miskick == Miskick::kTwisted || drawn.miskick == Miskick::kBackwards) PushAside(stray.place, most, dice);
  return drawn.glance ? *drawn.glance : stray;
}

Struck StrikeBall(const Kick& kick, Stray stray, const Incoming& incoming, const SpeedRange& possible) {
  const float steps = incoming.steps_per_second;
  // The ball rolls and spins against his foot: a part of that spin stays, and he strikes for the rest.
  const Movement next = {incoming.movement * steps, incoming.spin};
  const Vec3 off_foot = ReboundOffFoot(next, FootBetween(kick.velocity, incoming.movement, 1)).spin;
  const Vec3 spin_left = kick_contact::SpinOfKick(off_foot, kick.meant.bearing) * n.own.spin_left[int(kick.swing)];
  const auto strike = [&](const Vec3& velocity, const Vec3& spin_already) {
    const Movement struck = Strike({velocity, kick.spin - spin_already}, stray);
    return Movement{struck.velocity / steps, spin_already + struck.spin};
  };
  Movement ball = strike(kick.velocity * steps, spin_left);
  const float off_centre = std::sqrt(stray.place.height * stray.place.height + stray.place.side * stray.place.side + stray.place.depth * stray.place.depth);
  if (GoesToOtherSide(kick.meant.bearing, BearingOf(ball.velocity), incoming.facing)) {
    stray.place.side = stray.place.side * -1;
    ball = strike(kick.velocity * steps, spin_left);
  }

  // What the ball brings along itself comes off his foot; he adds what is missing.
  const Movement now = {incoming.velocity, incoming.spin};
  const Movement off = ReboundOffFoot(now, FootBetween(ball.velocity, now.velocity, HeldAgainst(now, ball.velocity)));
  const float wanted = Clamped(kick::KmhOf(Length(kick.velocity)), possible.least, possible.most);
  const float brings = Length(off.velocity) * ball_flight::kKmhPerMps;
  if (brings > wanted) return {{ball.velocity, kick_contact::SpinOfKick(off.spin, BearingOf(ball.velocity))}, off_centre};
  if (!(brings > n.own.slower_than)) return {ball, off_centre};
  const float missing = (wanted - brings) * kMpsPerKmh;
  ball = strike(Unit(kick.velocity) * missing, kick_contact::SpinOfKick(off.spin, BearingOf(ball.velocity)));
  ball.velocity = off.velocity / steps + ball.velocity;
  if (Dot(ball.spin, ball.spin) > n.spin_most * n.spin_most) ball.spin = Unit(ball.spin) * n.spin_most;
  return {ball, off_centre};
}

bool LosesBalance(const Footing& footing) {
  if (footing.is_pushed) return true;
  if (footing.chosen.height_band > n.stagger.highest_band || !footing.may_stagger || !(std::abs(footing.clip_turns) > n.stagger.turned_clip)) return false;
  const bool is_kick_with_backswing = footing.swing != Swing::kShort && footing.swing != Swing::kHeader;
  const Direction direction = footing.chosen.direction;
  switch (footing.miskick) {
    case Miskick::kBallTooFast:
      return is_kick_with_backswing && kick_error::IsBackwards(direction);
    case Miskick::kTwisted:
      if (footing.swing == Swing::kLong && (direction == Direction::kMinus90 || direction == Direction::kPlus90)) return true;
      return (footing.swing == Swing::kMiddle || footing.swing == Swing::kLong) && kick_error::IsBackwards(direction);
    case Miskick::kBackwards:
      return is_kick_with_backswing;
    case Miskick::kNone:
      return false;
  }
  return false;
}

}  // namespace pes::kick_launch
