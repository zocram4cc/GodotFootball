// The dice for the course of the ball.
#include <algorithm>
#include <cmath>

#include "../angles.hpp"
#include "launch.hpp"

namespace pes::kick_launch {
namespace {

using kick::Style;
using kick::Swing;
constexpr const Numbers& n = kPes;
constexpr float kPercent = 100, kThousand = 1000;
constexpr int kThousandAndNone = 1001;  // sides of a die for 0 to 1,000

float PlusOrMinus(Dice& dice, float plus_share) { return dice.Chance(int(plus_share * kPercent)) ? 1.0f : -1.0f; }
float Turned(float bearing, float by) { return Wrapped(by + Wrapped(bearing)); }

// An error drawn from its bell curve; `certain` of the most is always there.
constexpr float kBellMiddle = 50;
float FromMiddle(Dice& dice, float spread) { return std::abs(float(dice.RollBell(spread)) - kBellMiddle); }
float Strays(Dice& dice, const kick_error::Error& error, float certain) {
  return FromMiddle(dice, error.spread) * (1 - certain) * error.most / kBellMiddle + error.most * certain;
}
// PES multiplies in another order for the speed.
float SpeedStrays(Dice& dice, const kick_error::Error& error, float certain) {
  return FromMiddle(dice, error.spread) * ((1 - certain) * error.most) / kBellMiddle + error.most * certain;
}

// --- The ball too fast for him

struct Misses {
  float of[3];  // a big one, a middling one, a small one
};
struct MissedAlong {
  Misses misses;
  float plus_share;
  bool is_height;
};

std::optional<Stray> DrawGlance(const Kick& kick, Dice& dice) {
  const auto& by = n.glance;
  const float share = kick.failure.share;
  const float air = Rise(kick.ball_hop, by.in_the_air), hampered = Fall(kick.failure.control, by.control);
  const bool height_first = dice.Chance(int(air * by.height_first));

  MissedAlong side = {.plus_share = kick.errors.bearing.plus_share, .is_height = false}, height = {.plus_share = kick.errors.elevation.plus_share, .is_height = true};
  for (int size = 0; size < 3; ++size) {
    side.misses.of[size] = hampered * by.side[size].for_hampered + by.side[size].least;
    height.misses.of[size] = hampered * by.height[size].for_hampered * air + by.height[size].least;
    if (kick::IsHeader(kick.part)) height.misses.of[size] = height.misses.of[size] * (kick.chosen.height_band < by.high_header_band ? by.header : by.high_header);
  }

  bool misses = false;
  float missed[2];
  const MissedAlong axes[2] = {height_first ? height : side, height_first ? side : height};
  for (int nth = 0; nth < 2; ++nth) {
    const auto& [big, middling, small] = axes[nth].misses.of;
    float from = 0, to = small;
    if (dice.Chance(int(share * kPercent))) misses = true, from = middling, to = big;
    else if (dice.Chance(int(share * kPercent))) misses = true, from = small, to = middling;
    if (nth == 1) from = std::max(from - std::abs(missed[0]), 0.0f);
    const int roll = dice.Roll(kThousandAndNone);
    float sign = PlusOrMinus(dice, axes[nth].plus_share);
    if (axes[nth].is_height) sign = -sign;
    missed[nth] = sign * (float(roll) * (to - from) / kThousand + from);
  }
  if (!misses) return std::nullopt;

  constexpr float kEven = 0.5f;
  const auto draw = [&](float most, float plus_share) {
    const float sign = PlusOrMinus(dice, plus_share);
    return float(dice.Roll(kThousandAndNone)) * most / kThousand * share * sign;
  };
  Stray stray;
  stray.turn = draw(by.turn_most, kEven);
  stray.lift = draw(by.lift_most, kEven);
  stray.speed = draw(by.speed_most, kick.errors.speed.plus_share) + 1;
  stray.place = {missed[height_first ? 1 : 0], missed[height_first ? 0 : 1], 0};
  return stray;
}

// --- Twisted, or played behind himself

Course DrawMiskick(const Kick& kick, Dice& dice) {
  const auto& errors = kick.errors;
  const float turned = (0.5f - float(dice.Roll(1000)) * 0.5f / kThousand) * kQuarterTurn;
  const float part = Cosine(turned), most = std::max(errors.bearing.most, n.miskick_least);
  Course course;
  course.bearing = Turned(kick.meant.bearing, PlusOrMinus(dice, errors.bearing.plus_share) * most * part);
  const float rises = FromMiddle(dice, errors.elevation.spread) * errors.elevation.most / kBellMiddle;
  course.elevation = PlusOrMinus(dice, errors.elevation.plus_share) * rises + kick.meant.elevation;
  const float faster = Strays(dice, errors.speed, kick.failure.share);
  course.speed = (PlusOrMinus(dice, errors.speed.plus_share) * faster + 1) * kick.meant.speed;
  return course;
}

// --- A kick as he meant it, but for the errors

struct Aside {
  float by, sign;
};
Aside DrawAside(const Kick& kick, Dice& dice, float certain) {
  const float by = Strays(dice, kick.errors.bearing, certain);
  return {by, PlusOrMinus(dice, kick.errors.bearing.plus_share)};
}

// How far a shot into this corner may stray inwards.
float InwardsMost(const Kick& kick) {
  const auto& by = n.corner;
  const float hard = Rise(kick.gauge, by.gauge), ball_fast = Rise(kick.ball_speed, {kick.corner_ball_slow, kick.corner_ball_fast});
  const float inwards = std::min(hard * by.for_gauge + by.soft + ball_fast, 1.0f);
  const float side = kick.target.z >= 0 ? 1 : -1;
  const Vec3 innermost = {kick.target.x, kick.target.y, (kick.half_goal * by.outer - inwards * by.inwards_most) * side};
  return AngleBetween(Bearing(kick.ball, kick.target), Bearing(kick.ball, innermost));
}

Aside KeptInCorner(const Kick& kick, Aside aside, Dice& dice) {
  const float most = InwardsMost(kick), inwards = kick.target.z * kick.target.x >= 0 ? 1 : -1;
  for (int nth = 0; aside.sign == inwards && aside.by > most; ++nth) {
    if (nth == n.corner.draws_again) return {most, aside.sign};
    aside.by = FromMiddle(dice, kick.errors.bearing.spread) * kick.errors.bearing.most / kBellMiddle;
    aside.sign = PlusOrMinus(dice, kick.errors.bearing.plus_share);
  }
  return aside;
}

bool IsShotAtCorner(const Kick& kick) {
  if (!kick.is_shot || kick.is_aimed_by_user || !(kick.half_goal * n.corner.outer < std::abs(kick.target.z))) return false;
  return !kick_error::IsBackwards(kick.chosen.direction);
}

bool IsPlacedShot(Style style) { return style == Style::kShot || style == Style::kControlledShot || (style >= Style::kKnuckleShot && style <= Style::kShot14); }

// A chip gets flatter the faster he runs.
float ChipKeeps(const Kick& kick, Dice& dice) {
  const auto& by = n.chip;
  const float fast = Rise(kick.running_at_clip, kick.chips_well ? by.runs_with_skill : by.runs);
  float luck = float(dice.Roll(int(std::min(fast * float(by.luck_from), float(by.luck_most))))) / kThousand;
  if (kick.swing != Swing::kLong && !kick::IsScoop(kick.chosen.kind) && fast >= 1) luck = 1;
  return 1 - fast * by.lower * luck;
}

Course DrawErrors(const Kick& kick, float certain, Dice& dice) {
  Aside aside = DrawAside(kick, dice, certain);
  if (kick.is_manual) aside.by = 0;
  else if (IsShotAtCorner(kick)) aside = KeptInCorner(kick, aside, dice);
  Course course;
  course.bearing = Turned(kick.meant.bearing, aside.sign * aside.by);

  float rises = Strays(dice, kick.errors.elevation, certain);
  const float up = PlusOrMinus(dice, kick.errors.elevation.plus_share);
  if (kick.ball.y < n.glance.in_the_air.from && IsPlacedShot(kick.style) && up < 0) rises = rises * n.low_shot_strays_down;
  course.elevation = up * rises + kick.meant.elevation;
  if (kick.style == Style::kChipShot && kick.chosen.height_band <= n.chip.highest_band) course.elevation = course.elevation * ChipKeeps(kick, dice);

  const float faster = SpeedStrays(dice, kick.errors.speed, certain);
  course.speed = (PlusOrMinus(dice, kick.errors.speed.plus_share) * faster + 1) * kick.meant.speed;
  return course;
}

}  // namespace

Course CourseOf(const Vec3& velocity) {
  return {BearingOf(velocity), ArcTangent(velocity.y, kick::FlatLength(velocity)) * kDegreesPerRadian, Length(velocity)};
}

Drawn DrawCourse(const Kick& kick, Dice& dice) {
  switch (kick.failure.miskick) {
    case Miskick::kBallTooFast:
      if (const auto glance = DrawGlance(kick, dice)) return {kick.meant, Miskick::kBallTooFast, glance};
      return {DrawErrors(kick, 0, dice), Miskick::kNone, {}};
    case Miskick::kTwisted:
    case Miskick::kBackwards:
      return {DrawMiskick(kick, dice), kick.failure.miskick, {}};
    case Miskick::kNone:
      break;
  }
  return {DrawErrors(kick, kick.failure.share, dice), Miskick::kNone, {}};
}

}  // namespace pes::kick_launch
