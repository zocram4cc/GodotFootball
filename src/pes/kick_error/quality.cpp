// How good the kick is: the contact with the ball, what he tries, a ball played as it comes, the opponents.
#include <algorithm>
#include <cmath>

#include "../angles.hpp"
#include "error.hpp"

namespace pes::kick_error {
namespace {

using kick::Direction;
using kick::Part;
using kick::Style;
using kick::Swing;
constexpr const Numbers& n = kPes;
constexpr float kPercent = 100;

float TurnedFromBall(const Kick& kick) { return AngleBetween(Wrapped(kick.facing), kick.bearing); }

// --- The contact

bool IsAwkward(const Kick& kick) {
  constexpr uint16_t kHalfVolleyBeside = 2545;  // clip kick_mid_3_0_inside_y0_f045_side
  const int kind = kick.chosen.kind;
  if (kick::IsLateKick(kind) || kick.is_late || kick.clip == kHalfVolleyBeside) return false;
  return kick::IsStretchedKind(kind) || kick::IsBackwardKind(kind) || kick::IsSidewaysKind(kind);
}

float OfThePart(Part part) {
  switch (part) {
    case Part::kDivingHead: return n.contact.diving_header;
    case Part::kOverhead: return n.contact.overhead;
    case Part::kHighVolley: return n.contact.high_volley;
    case Part::kFalling: return n.contact.falling;
    case Part::kRabona: return n.contact.rabona;
    case Part::kHeel: return n.contact.heel;
    default: return 1;
  }
}

float SpeedThatDisturbs(const Kick& kick) {
  const auto& by = n.contact.running;
  const float limit = Rise(TurnedFromBall(kick), by.turned) * Of(by.limit_more_when_turned, kick.swing, 0) + by.limit;
  return limit < kick.moving_flat ? (by.sprint - limit) * kick.sprint * 0.01f + limit : kick.moving_flat;
}

float KeptWhileRunning(const Kick& kick, float across) {
  const auto& by = n.contact.running;
  const float percent = across * kPercent;
  const Band speeds = {by.from - percent * by.from_less / kPercent, by.to - percent * by.to_less / kPercent};
  return 1 - ((1 - kick.skill) * by.loss_without_skill + by.loss) * Rise(SpeedThatDisturbs(kick), speeds);
}

bool IsByDirection(Part part) { return (part >= Part::kInfront && part <= Part::kFalling) || part == Part::kInfrontOrInside; }

float KeptByDirection(const Kick& kick) {
  const auto& c = n.contact;
  const bool runs = kick.chosen.on_the_run != 0;
  if (IsBackwards(kick.chosen.direction)) return float(double(kick.skill) * c.backwards_by_skill + (runs ? c.backwards_on_the_run : c.backwards));
  if (kick.chosen.direction != Direction::kMinus90 && kick.chosen.direction != Direction::kPlus90) return 1;
  const float lacks = 1 - kick.skill;
  if (kick.swing == Swing::kLong) return 1 - (lacks * (runs ? c.long_across_without_skill_on_the_run : c.long_across_without_skill) + c.long_across);
  return 1 - lacks * (runs ? c.across_without_skill_on_the_run : c.across_without_skill);
}

bool MeetsItLate(const Kick& kick) { return kick::IsLateKick(kick.chosen.kind) || kick::IsVeryLateKick(kick.chosen.kind) || kick.is_late; }

// The ball rolls or bounces while he strikes it.
float KeptOfMovingBall(const Kick& kick) {
  const auto& by = n.contact.moving;
  const bool is_late = MeetsItLate(kick);
  const float low = Fall(is_late ? kick.height_next - kBall : kick.height_next, by.height);
  float speed = kick.ball_speed_flat_next;
  if (!kick::IsHeader(kick.part) && kick.plays_first_time_well) speed = speed * by.with_skill;
  if (is_late) speed = speed * by.late;
  const float fast = Rise(speed, {Of(by.slow, kick.swing, by.slow.of[3]), Of(by.fast, kick.swing, by.fast.of[3])});
  return 1 - (fast * by.more + by.least) * (1 - low * low) * Of(by.loss, kick.swing, by.loss.of[3]);
}

float ContactOf(const Kick& kick) {
  const auto& c = n.contact;
  constexpr int kHighest = 9;
  float quality = Of(c.swing, kick.swing, 1) * OfThePart(kick.part);
  if (IsAwkward(kick)) quality = quality * Of(c.awkward, kick.swing, c.awkward.of[int(Swing::kLong)]);

  const float across = Rise(AngleBetween(Wrapped(kick.facing), kick.wanted_bearing), c.running.across);
  quality = quality * KeptWhileRunning(kick, across);
  if (IsByDirection(kick.part)) quality = quality * KeptByDirection(kick);
  else if (kick::IsHeader(kick.part) || kick.part == Part::kOutside || kick.part == Part::kToe) quality = quality * (1 - across * across * c.across_loss);

  if (kick::IsHeader(kick.part)) {
    if (kick.chosen.height_band == kHighest) quality = quality * (kick.chosen.on_the_run ? c.high_header_on_the_run : c.high_header);
  } else if (kick.part != Part::kBrokenOff && kick.clip_has_one_contact) {
    quality = quality * KeptOfMovingBall(kick);
  }
  return quality;
}

// --- What he tries

float EffortOfShot(const Kick& kick) {
  const auto& e = n.effort;
  float gauge = Rise(kick.gauge, e.gauge);
  const float height = Sine(Rise(kick.elevation_exact, e.shot_elevation) * kQuarterTurn);
  if (kick.is_aimed_by_user) {
    const float high = Rise(kick.target_height, {kBallRadius, kick.goal_height * e.aimed_height_of_goal});
    gauge = gauge > high ? gauge : high;  // a NaN height is taken, as by PES's maxss
  }
  if (kick.style == Style::kChipShot) return 1 - Sine(Clamped(gauge * kQuarterTurn, 0, kQuarterTurn) * e.chip_turn);
  if (kick.style == Style::kControlledShot) return 1 - gauge * e.controlled_by_gauge - height * e.controlled_by_height;
  return 1 - gauge * e.by_gauge - height * e.by_height;
}

const Numbers::Effort::Pass& PassOf(Style style) {
  if (style >= Style::kGroundPass && style <= Style::kThroughPass) return n.effort.ground;
  return style == Style::kLowPass ? n.effort.low : n.effort.other;
}

float EffortOfPass(const Kick& kick) {
  const auto& e = n.effort;
  const auto& pass = PassOf(kick.style);
  const float farther = kick.skill * e.speed_by_skill;
  float tried = Rise(kick.speed, {farther + pass.speed.from, farther + pass.speed.to});
  if (kick.chosen.height_band == 0) {
    const float high = Rise(kick.elevation_exact, e.pass_elevation);
    tried = tried > high ? tried : high;
  }
  return 1 - tried * (Clamped(1 - kick.skill * e.loss_less_for_skill, 0, 1) * pass.loss);
}

float EffortOf(const Kick& kick) { return kick.is_shot && !kick::IsHeader(kick.part) ? EffortOfShot(kick) : EffortOfPass(kick); }

// --- A ball played as it comes

Band MeetingSpeeds(const Kick& kick) {
  const auto& by = n.first_time;
  Band speeds = {kick.skill * by.by_skill + by.slow, kick.skill * by.by_skill + by.fast};
  const Direction direction = kick.chosen.direction;
  const bool is_short = kick.swing == Swing::kShort, is_header = kick.swing == Swing::kHeader;
  if (direction == Direction::kMinus90 || direction == Direction::kPlus90) {
    if (is_short || is_header) speeds.from = float(double(speeds.from) + by.across);
  } else if (direction >= Direction::kMinus45 && direction <= Direction::kPlus45) {
    const Numbers::FirstTime::Easier none = {0, 0};
    const auto& easier = is_header ? by.ahead_header : is_short ? by.ahead_short : kick.swing == Swing::kMiddle ? by.ahead_middle : none;
    speeds = {speeds.from + easier.slow, speeds.to + easier.fast};
  }
  return speeds;
}

struct FirstTime {
  float direction, elevation;
};
FirstTime FirstTimeOf(const Kick& kick) {
  if (!kick.clip_has_one_contact) return {1, 1};
  const auto& by = n.first_time;
  const float lacks = 1 - kick.skill;
  float speed = (kick.meeting + kick.ball_speed) * 0.5f;
  if (!kick::IsHeader(kick.part) && kick.plays_first_time_well) speed = speed * by.with_skill;
  if (MeetsItLate(kick)) speed = speed * by.late;

  const float fast = Rise(speed, MeetingSpeeds(kick));
  const float less = kick.skill * by.side_less_for_skill;
  const float along = Fall(AngleBetween(Wrapped(kick.facing), kick.ball_bearing_next), {by.side_from - less, by.side_to - less});
  const float high = Rise(kick.height, by.height);
  const float awkward = (1 - Sine(along * kQuarterTurn + kQuarterTurn)) * (((1 - fast) * high + fast) * by.height_more + by.height_least);
  const float loss = lacks * by.loss_without_skill + by.loss;
  const float twice = std::min(1.0f, fast + fast);  // here and below, the order is for PES's minss and maxss: a NaN
  const float direction = (1 - Sine(fast * kQuarterTurn) * loss) * (1 - (twice + twice) * awkward * loss);
  const float elevation = 1 - (lacks * by.elevation_loss_without_skill + by.elevation_loss) * (1 - awkward) * Rise(speed, by.elevation_speed);
  return {direction, elevation * direction};
}

// PES's way to bring four qualities together: the best first, each time the lower one times the mean of the higher one and 1.
float Together(float a, float b, float c, float d) {
  float qualities[] = {a, b, c, d};
  std::sort(std::begin(qualities), std::end(qualities), std::greater<>());
  float all = 1;
  for (const float quality : qualities) {
    const float higher = std::max(quality, all), lower = std::min(quality, all);
    all = (higher * lower + lower) * 0.5f;
  }
  return all;
}

float PartOfContactInElevation(const Kick& kick) {
  if (kick.part != Part::kOverhead && kick.part != Part::kHighVolley) return n.elevation_part;
  return kick.clears_acrobatically || kick.strikes_acrobatically ? n.elevation_part_acrobat : n.elevation_part_in_the_air;
}

}  // namespace

float ForcedShare(const Kick& kick) {
  const auto& by = n.forced;
  if (kick.swing != Swing::kMiddle) return 0;
  float forced = 0;
  switch (WayOf(kick.chosen.direction)) {
    case Way::kBackwards: forced = Rise(kick.speed, by.backwards) * by.at_most; break;
    case Way::kAcross: forced = Rise(kick.speed, by.across) * by.at_most; break;
    case Way::kAhead: forced = Rise(kick.speed, by.ahead) * by.at_most; break;
    case Way::kNone: break;
  }
  return IsLofted(kick.style) ? forced * by.lofted_more + by.lofted_least : forced;
}

float Hampered(const Kick& kick) {
  const auto& by = n.pressure;
  constexpr int kFeint = 110;
  if (!kick.is_open_play) return 0;
  const bool is_header = kick::IsHeader(kick.part);
  float hampered = is_header ? std::min(1.0f, kick.hampered * by.header_more) : kick.hampered;
  hampered = hampered * hampered;
  if (kick.chosen.kind == kFeint) hampered = hampered * by.fake;

  const auto duel_of = [&](int stronger_by) { return by.duel_strength - Rise(float(stronger_by), by.stronger_by) * by.duel_strength_less; };
  if (is_header) {
    if (!kick.bumped_stronger_by) return hampered;
    const float duel = duel_of(*kick.bumped_stronger_by);
    return (1 - duel) * hampered + duel * by.duel;
  }
  float duel = 0;
  if (kick.near) {
    const auto& he = *kick.near;
    const Band fades = {float(he.frames_per_second / by.duel_fades_from_part_of_s), float(he.frames_per_second)};
    const float recent = he.is_in_a_duel ? 1 : Fall(float(he.frames_since_duel), fades);
    duel = duel_of(he.stronger_by) * recent * Fall(he.distance, by.duel_distance);
  }
  return (1 - kick.skill * by.skill_helps) * (hampered * by.open) * (1 - duel) + duel * by.duel;
}

Qualities QualitiesOf(const Kick& kick) {
  const float effort = EffortOf(kick), contact = ContactOf(kick), free = 1 - Hampered(kick) * n.pressure.loss;
  const FirstTime first_time = FirstTimeOf(kick);
  const float by_skill = kick.skill * n.spread_by_skill + n.spread_least;
  const float part = PartOfContactInElevation(kick);
  const float for_elevation = part * contact + (1 - part);
  const float for_speed = contact * n.speed_part + n.speed_least;
  const float backwards = IsBackwards(kick.chosen.direction) ? n.speed_backwards : 1;
  return {
      .bearing = Together(effort, contact, first_time.direction, free),
      .elevation = Together(effort, for_elevation, first_time.elevation, free),
      .speed = Together(effort, for_speed * backwards, first_time.direction, free),
      .bearing_spread = Together(effort, by_skill * contact, first_time.direction, free),
      .elevation_spread = Together(effort, by_skill * for_elevation, first_time.direction, free),
      .speed_spread = Together(effort, by_skill * for_speed * backwards, first_time.direction, free),
  };
}

}  // namespace pes::kick_error
