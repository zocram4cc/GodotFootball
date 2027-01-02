// The order of the sums is PES's: another one rounds differently.
#include "advantage.hpp"

#include <cmath>

namespace pes::referee {
namespace {

constexpr unsigned kDecidesInTheLast = 3;  // third of the hold
constexpr float kBallOnItsWay_m = 3.0f;
constexpr float kClearlyFirst_m = 5.0f;
constexpr unsigned kNearlyOver = 6;    // logic frames
constexpr unsigned kEventSettles = 5;  // logic frames
constexpr int kTightOffside = 2;       // under a metre

float Distance(Point a, Point b) {
  const float x = a.x - b.x, z = a.z - b.z;
  return std::sqrt(z * z + x * x);
}

}  // namespace

bool MayWaveOn(const PendingFoul& foul) {
  if (foul.hold / kDecidesInTheLast < foul.hold_left) return false;
  if (foul.kind == FoulKind::kSimulation || foul.kind == FoulKind::kOffside) return false;
  return !foul.on_a_diver;
}

Asks WhatWavingOnTakes(Severity severity, bool is_penalty, bool is_booked, bool victim_is_down) {
  if (is_penalty || severity == Severity::kRed) return Asks::kNever;
  if (severity == Severity::kYellow) return is_booked ? Asks::kNever : Asks::kClearChance;
  return victim_is_down ? Asks::kChance : Asks::kAnything;
}

LastBallEvent KindOfBallEvent(unsigned pes_number) {
  switch (pes_number) {
    case 1: case 2: case 3: case 4: case 6: return LastBallEvent::kPlayed;
    case 7: case 11: case 12: case 13: return LastBallEvent::kNeutral;
    default: return LastBallEvent::kOther;
  }
}

bool FouledSideIsNearer(const Chase& chase) {
  const float travelled = Distance(chase.ball_when_touched, chase.ball);
  if (kBallOnItsWay_m > travelled) return !(Distance(chase.fouled, chase.ball) > Distance(chase.fouling, chase.ball));
  return !(Distance(chase.fouled, chase.ball_expected) > Distance(chase.fouling, chase.ball_expected) + travelled);
}

unsigned TimeLeft(unsigned left, unsigned ticks_per_second, bool fouled_side_has_it, bool fouled_side_just_played) {
  --left;
  if (fouled_side_has_it && left) --left;
  if (fouled_side_just_played) left -= left < ticks_per_second ? left : ticks_per_second;
  return left;
}

bool LooksAtTheRace(unsigned pes_number) { return pes_number == 0 || pes_number == 4 || pes_number > 7; }

bool OtherSideWinsIt(const Race& race, unsigned left) {
  // The two tests of the distances to the ball differ only for a NaN.
  if (race.fouling_to_ball >= race.fouled_to_ball) return false;
  if (race.fouled_to_expected >= race.fouling_to_expected + kClearlyFirst_m) return true;
  return left < kNearlyOver && race.fouled_to_ball > race.fouling_to_ball && race.fouled_to_expected > race.fouling_to_expected;
}

bool WhistleWaits(FoulKind kind, int offside_degree, const Attack& attack) {
  if (kind != FoulKind::kDirect && !(kind == FoulKind::kOffside && offside_degree == kTightOffside)) return false;
  return attack.since_last_event < kEventSettles || attack.heads_for_goal || attack.shot || attack.about_to_shoot;
}

}  // namespace pes::referee
