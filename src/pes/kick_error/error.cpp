#include "error.hpp"

#include <algorithm>

#include "../angles.hpp"

namespace pes::kick_error {
namespace {

using kick::Direction;
using kick::Swing;
constexpr const Numbers& n = kPes;

constexpr float kPercent = 100;
float InPercent(float share, float of) { return share * kPercent * of / kPercent; }

Error ErrorOf(float most, float quality, float plus_share, float spread_quality) {
  return {(1 - quality) * most, plus_share, (1 - spread_quality) * n.size.spread * (1 - spread_quality) + n.size.least_spread};
}

// --- Miskicks, by their chance

float TooFast(const Kick& kick, float hampered, float placing) {
  const auto& by = n.too_fast;
  if (kick.swing == Swing::kBrokenOff) return 0;
  auto speeds = by.of[int(kick.swing)];
  if (kick.swing == Swing::kMiddle) {
    const float forced = ForcedShare(kick);
    speeds.from = speeds.from - InPercent(forced, by.forced_less.from), speeds.from_skilled = speeds.from_skilled - InPercent(forced, by.forced_less.from_skilled);
    speeds.to = speeds.to - InPercent(forced, by.forced_less.to), speeds.to_skilled = speeds.to_skilled - InPercent(forced, by.forced_less.to_skilled);
  } else if (kick.swing == Swing::kHeader) {
    const float on_the_run = kick.chosen.on_the_run ? by.header_on_the_run : 0;
    const float from_less = hampered * by.header_from_hampered, to_less = hampered * by.header_to_hampered;
    speeds.from = speeds.from + on_the_run - from_less, speeds.from_skilled = speeds.from_skilled + on_the_run - from_less;
    speeds.to = speeds.to + on_the_run - to_less, speeds.to_skilled = speeds.to_skilled + on_the_run - to_less;
  }
  const Band ball = {Between(speeds.from, speeds.from_skilled, kick.skill) * placing, Between(speeds.to, speeds.to_skilled, kick.skill) * placing};

  float speed = (kick.meeting + kick.ball_speed) * 0.5f;
  if (!kick::IsHeader(kick.part) && kick.plays_first_time_well) speed = speed * by.with_skill;
  const float skill = Clamped(kick.skill, 0, 1);
  return (by.chance.of[int(kick.swing)] - skill * skill * by.less_for_skill.of[int(kick.swing)]) * Rise(speed, ball);
}

float Twisted(const Kick& kick) {
  const auto& by = n.twisted;
  const auto& running = n.contact.running;
  if (kick.swing == Swing::kBrokenOff) return 0;
  const int swing = int(kick.swing);
  const float turned_from_ball = AngleBetween(Wrapped(kick.facing), kick.bearing);

  const float limit = Rise(turned_from_ball, running.turned) * running.limit_more_when_turned.of[swing] + running.limit;
  const float speed = limit < kick.moving ? (running.sprint - limit) * kick.sprint * 0.01f + limit : kick.moving;
  const float runs = Rise(speed, {by.runs_from, by.runs_to - Rise(turned_from_ball, by.turned) * by.runs_to_less});
  const float lacks = 1 - kick.skill * by.less_for_skill;
  const float turned = Rise(turned_from_ball, {by.turned_from - lacks * by.turned_from_less * runs, by.turned_to.of[swing] - lacks * by.turned_to_less.of[swing] * runs});

  const bool is_lofted = IsLofted(kick.style);
  const auto& chance = is_lofted ? by.lofted[swing] : by.of[swing];
  const float least = runs * lacks * chance.least, most = lacks * chance.most * runs;
  // For a header PES adds the running itself, surely by mistake.
  const float failing = turned * (most - least) + (kick.swing == Swing::kHeader ? runs : least);

  float skill = kick.skill;
  if (kick.part == kick::Part::kFalling) skill = skill * by.falling;
  else if (kick::IsStretchedKind(kick.chosen.kind)) skill = skill * by.stretched;
  return failing * (1 - skill * (is_lofted ? by.skill_helps_lofted : by.skill_helps).of[swing]);
}

float Backwards(const Kick& kick) {
  const auto& by = n.backwards;
  if (!IsBackwards(kick.chosen.direction) || kick.swing == Swing::kBrokenOff) return 0;
  const bool runs = kick.chosen.on_the_run != 0;
  auto chance = (runs ? by.on_the_run : by.of)[int(kick.swing)];
  if (kick.swing == Swing::kMiddle) {
    const float forced = ForcedShare(kick) * (runs ? by.forced_on_the_run : by.forced);
    chance.unskilled = chance.unskilled + forced, chance.skilled = chance.skilled + forced;
  }
  return chance.unskilled - (chance.unskilled - chance.skilled) * kick.skill;
}

}  // namespace

Direction DirectionOf(const Kick& kick) {
  // Clips of PES's that send the ball another way than their row says.
  constexpr uint16_t kInsideOfRow45[] = {2480, 2484, 2625, 2626, 2629}, kInstepBesideHim = 2494, kHeelsOfRow135[] = {2592, 2685};
  constexpr int kMiddleInsideToTheFront = 43, kShortInsideToTheFront = 58;
  Direction direction = kick.direction_chosen;
  if (std::find(std::begin(kInsideOfRow45), std::end(kInsideOfRow45), kick.clip) != std::end(kInsideOfRow45)) {
    if (kick.chosen.kind == kMiddleInsideToTheFront || kick.chosen.kind == kShortInsideToTheFront) direction = Direction::kAhead;
  } else if (kick.clip == kInstepBesideHim) {
    direction = Direction::kPlus135;
  } else if (std::find(std::begin(kHeelsOfRow135), std::end(kHeelsOfRow135), kick.clip) != std::end(kHeelsOfRow135)) {
    direction = Direction::kPlus90;
  }

  const bool on_the_run = kick.chosen.on_the_run == 1;
  if (!kick.swings || kick.swing > Swing::kLong || !(on_the_run || kick.swing == Swing::kLong)) return direction;
  float turned = Signed(kick.bearing - Wrapped(kick.facing_at_start));
  if (kick.with_left) turned = -turned;
  if (turned > n.turned.right_back) return Direction::kBehindPlus;
  return turned > (kick.chosen.on_the_run ? n.turned.half_back_on_the_run : n.turned.half_back).of[int(kick.swing)] ? Direction::kPlus135 : direction;
}

Errors ErrorsOf(const Kick& kick) {
  const Qualities quality = QualitiesOf(kick);
  const Sides sides = SidesOf(kick);
  const bool is_long_shot = kick.is_shot && (kick.swing == Swing::kMiddle || kick.swing == Swing::kLong) && !IsBackwards(kick.chosen.direction);
  const float speed = is_long_shot ? quality.speed * n.size.long_shot_part + n.size.long_shot_from : quality.speed;
  Errors errors = {
      .bearing = ErrorOf(n.size.bearing, quality.bearing, sides.bearing, quality.bearing_spread),
      .elevation = ErrorOf(n.size.elevation, quality.elevation, sides.elevation, quality.elevation_spread),
      .speed = ErrorOf(n.size.speed, speed, sides.speed, quality.speed_spread),
  };
  PutRightByClip(kick, errors);
  return errors;
}

Failure FailureOf(const Kick& kick, Dice& dice) {
  Failure failure;
  if (kick.users_errors_are_off) return failure;
  const float hampered = Clamped(Hampered(kick), 0, 1), placing = PlacingOf(kick);
  failure.control = std::min(1 - hampered * n.sure, placing);  // PES's minss: a NaN placing gives the other

  const float too_fast = TooFast(kick, hampered, placing), twisted = Twisted(kick), backwards = Backwards(kick);
  Miskick miskick = Miskick::kNone;
  float chance = 0;
  if (too_fast > 0) miskick = Miskick::kBallTooFast, chance = too_fast;
  if (twisted > chance) miskick = Miskick::kTwisted, chance = twisted;
  if (IsBackwards(kick.chosen.direction) && backwards > chance) miskick = Miskick::kBackwards, chance = backwards;

  if (miskick == Miskick::kBallTooFast) {  // no die: it always spoils so much of the kick
    failure.miskick = miskick, failure.share = chance;
  } else if (dice.Chance(int(chance * kPercent))) {
    failure.miskick = miskick, failure.share = 1;
  } else if (dice.Chance(int(chance * kPercent))) {
    failure.share = Clamped(chance, 0, 1);
  }
  return failure;
}

}  // namespace pes::kick_error
