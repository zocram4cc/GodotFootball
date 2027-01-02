// The order of the sums is PES's: another one rounds differently.
#include "pace.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "../ramp.hpp"

namespace pes::running {
namespace {

constexpr float Width(const Range& range) { return range.to - range.from; }
float Rise(float x, const Range& range) { return pes::Rise(x, range.from, range.to); }
float Fall(float x, const Range& range) { return pes::Fall(x, range.from, range.to); }

// PES reckons a loss in percent. The way there and back rounds.
float Loss(float share, float whole) {
  constexpr float kPercent = 100;
  return share * kPercent * whole / kPercent;
}

int FirstAbove(float pace, const float (&marks)[3]) { return int(std::upper_bound(std::begin(marks), std::end(marks), pace) - std::begin(marks)); }

}  // namespace

float HighestPace(float body, float speed, int breath, const Numbers& numbers) {
  const auto& n = numbers.highest;
  const float for_his_body = n.by_body.from - Rise(body, numbers.body) * (n.by_body.from - n.by_body.to);
  const float left_of_speed = speed - pes::Fall(float(breath), 0, n.out_of_breath) * n.speed_lost;
  const float fast = Rise(left_of_speed, n.speed);
  return for_his_body - (Width(n.by_speed) - fast * fast * Width(n.by_speed));
}

float Nimbleness(float ability, int breath, const Numbers& numbers) {
  const auto& n = numbers.change;
  if (breath <= n.short_of_breath) ability -= float(n.short_of_breath) - float(breath);
  return Rise(ability, n.acceleration);
}

float SecondsToChange(float wanted, float now, const Legs& legs, float ticks_per_second, const Numbers& numbers) {
  const auto& n = numbers.change;
  const float change = std::abs(wanted - now) < n.nothing ? 0 : wanted - now;
  const float nimble = legs.nimbleness * legs.nimbleness;
  if (now >= n.fast_from && wanted > now) {
    const float a_tick = (legs.highest_pace - n.fast_from) / (ticks_per_second * (n.sprint_s - nimble * n.sprint_less_s));
    return change / a_tick / ticks_per_second;
  }
  if (change >= 0) return (n.start_s - nimble * n.start_less_s) * change;
  if (legs.brakes_gently && now <= n.fast_from) return change * -n.gentle_brake_s;
  return (nimble * n.brake_less_s - n.brake_s) * change;
}

float PaceAfterATick(float wanted, float now, const Legs& legs, float ticks_per_second, const Numbers& numbers) {
  const float reachable = std::clamp(wanted, 0.0f, legs.highest_pace);
  const float seconds = SecondsToChange(reachable, now, legs, ticks_per_second, numbers), tick = 1 / ticks_per_second;
  if (!(seconds >= tick)) return reachable;
  return std::clamp(tick / seconds * (reachable - now) + now, 0.0f, legs.highest_pace);
}

float PaceOfSpeed(float speed_kmh, float body, bool may_stroll, const Numbers& numbers) {
  constexpr float kMPerSOfKmh = 0.2777778f;
  const float speed = speed_kmh * kMPerSOfKmh / body;
  const auto& knots = numbers.pace_of_speed;
  constexpr int kLast = std::size(kPes.pace_of_speed) - 1;
  for (int i = 0; i < kLast; ++i) {
    const auto &above = knots[i], &below = knots[i + 1];
    if (!(speed >= below.speed_mPerS)) continue;  // a speed that is no number passes every band, as PES
    const float share = std::min((speed - below.speed_mPerS) / (above.speed_mPerS - below.speed_mPerS), 1.0f);
    const float pace = may_stroll && i == kLast - 1 ? share * above.pace : (above.pace - below.pace) * share + below.pace;
    return std::clamp(pace, 0.0f, 1.0f);
  }
  return 0;
}

float SpeedOfPace_mPerS(float pace, float body, const Numbers& numbers) {
  const auto& parts = numbers.speed_of_pace;
  pace = std::max(pace, parts[0].pace.from);
  if (!(pace >= parts[0].pace.from)) return 0;  // no number at all
  const auto& part = pace >= parts[2].pace.from ? parts[2] : pace >= parts[1].pace.from ? parts[1] : parts[0];
  const float more = (pace - part.pace.from) / Width(part.pace) * part.more_mPerS;
  return body * part.speed_mPerS + (part.more_with_the_body ? more * body : more);
}

float PaceOfGait(Gait gait, bool may_stroll, const Numbers& numbers) {
  if (gait < Gait::kWalk || gait > Gait::kSprint || (gait == Gait::kWalk && may_stroll)) return 0;
  return numbers.pace_of_gait[int(gait)];
}

Gait GaitOfPace(float pace, const Numbers& numbers) { return Gait(FirstAbove(pace, numbers.gait_below)); }

int MotionOfPace(float pace, const Numbers& numbers) { return FirstAbove(pace, numbers.motion_below); }

float SettledPace(float pace, float speed_kmh, float highest_pace, const Numbers& numbers) {
  const auto& n = numbers.settled;
  if (pace >= n.between.from && pace <= n.between.to) pace = n.run;
  if (pace > n.jog && speed_kmh < n.still_slow_kmh) return n.jog;
  const bool runs = pace > n.run && speed_kmh > n.runs_kmh.from && speed_kmh < n.runs_kmh.to;
  return runs && pace < highest_pace * n.of_highest ? n.run : pace;
}

float PaceInATurn(float pace, float turn, const Numbers& numbers) {
  const auto& n = numbers.turning;
  if (pace <= n.from_pace) return pace;
  const float sharp = std::abs(turn) < n.straight ? 0 : std::min(std::abs(turn) / n.right_angle, 1.0f);
  return (1 - sharp) * (pace - n.from_pace) + n.from_pace;
}

float PaceBesideAStrongerMan(float pace, const Shoulder& shoulder, const Numbers& numbers) {
  const auto& n = numbers.shoulder;
  if (!(Rise(shoulder.opponents_strength, n.strength) * n.more_reach + n.reach > shoulder.distance)) return pace;
  const float beside = Fall(shoulder.angle, n.angle), stronger = pes::Rise(shoulder.opponents_strength - shoulder.his_strength, 0, n.much_stronger);
  return pace * (1 - beside * stronger * n.slows);
}

float ShareHeRunsWith(Errand errand, float defensive_awareness, float energy, const Numbers& numbers) {
  const auto& n = numbers.effort;
  const float tired = Fall(energy, n.tired);
  switch (errand) {
    case Errand::kAllOut: return 1;
    case Errand::kOfficial: return n.others;
    case Errand::kBusy: return n.busy - Loss(tired, n.busy - n.busy_tired);
    case Errand::kAttacks: return n.others - Loss(tired, n.others - n.attacks_tired);
    case Errand::kDefends: break;
  }
  const float fresh = n.others - Loss(Fall(defensive_awareness, n.defensive_awareness), n.others - n.defends_badly);
  return fresh + Loss(tired, n.defends_tired - fresh);
}

float PaceBehindTouched(float pace, const Touched& man, const Numbers& numbers) {
  const auto& n = numbers.bump;
  const bool runs_into_him = std::abs(man.aside) < n.aside && man.ahead > n.ahead && man.comes_away_kmh < -n.closing_kmh;
  return pace > n.from_pace && runs_into_him ? pace * n.keeps : pace;
}

float PlayingAStep(float body, const Numbers& numbers) {
  const auto& n = numbers.playing;
  return Fall(body, numbers.body) * n.step_small_body + n.slowest;
}

float PlayingATurn(float body, float nimbleness, const Numbers& numbers) {
  const auto& n = numbers.playing;
  return nimbleness * nimbleness * n.turn_nimble + n.slowest + Fall(body, numbers.body) * n.turn_small_body;
}

}  // namespace pes::running
