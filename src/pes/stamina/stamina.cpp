// The order of the sums is PES's: another one rounds differently.
#include "stamina.hpp"

#include <algorithm>

namespace pes::stamina {
namespace {

// The tank, for a match of length 1.
constexpr float kSmallestTank = 16000.0f, kGoalkeepersTank = 8000.0f;
constexpr int kEnergyPerAbility = 400;
constexpr int kAbilityFloor = 5, kFreshnessFloor_pct = 10;
constexpr struct { int from, percent; } kAbilityCountsAs[] = {{95, 140}, {90, 130}, {80, 120}, {70, 110}};

// Breath, in units of a tick at 48 ticks a second.
constexpr float kBreathTicksPerSecond = 48.0f;
constexpr float kBreathRest = 6.0f, kBreathSprint = 9.0f;
constexpr float kSprintFrom_kmh = 22.0f;

// Energy: units a sixtieth of a second.
constexpr int kEnergyTicksPerSecond = 60;
constexpr int kByPace[] = {19, 17, 9, -5, -9};  // standing to sprinting
constexpr int kOutOfBreath = 3, kStrain = 5;    // the base cost, and what a unit of it weighs
constexpr int kExhausted = 10;                  // less than this is nothing
constexpr float kEmptiedPerSecond = 50.0f;      // strain that empties any tank in a tick

constexpr float kHalfTime = 9000.0f, kHalfTimeKinds1To2 = 3600.0f, kHalfTimeKinds3To6 = 7200.0f;
constexpr float kExtraTime = 5400.0f, kExtraTimeKinds1To2 = 1800.0f, kExtraTimeKinds3To6 = 3600.0f;

int CountedAbility(int ability) {
  if (ability < kAbilityFloor) return kAbilityFloor;
  for (const auto& step : kAbilityCountsAs)
    if (ability >= step.from) return ability * step.percent / 100;
  return ability;
}

}  // namespace

int TankSize(int stamina_ability, Form form, int place_kind, float match_length) {
  float tank = float(CountedAbility(stamina_ability) * kEnergyPerAbility) * match_length;
  switch (form) {
    case Form::kTop: tank += match_length * 6000.0f; break;
    case Form::kGood: tank += match_length * 2000.0f; break;
    case Form::kNormal: break;
    case Form::kPoor: tank -= match_length * 4000.0f; break;
    case Form::kTerrible: tank -= match_length * 8000.0f; break;
  }
  if (place_kind == kGoalkeeper) tank += match_length * kGoalkeepersTank;
  return int(std::max(tank, match_length * kSmallestTank));
}

int EnergyAtStart(int tank, int freshness_percent) { return tank * std::max(freshness_percent, kFreshnessFloor_pct) / 100; }

int BreathChange(const Breathing& now, float ticks_per_second) {
  const float unit = kBreathTicksPerSecond / ticks_per_second;
  int change = int(unit * kBreathRest);
  if (now.speed_kmh > kSprintFrom_kmh) change = int(float(change) - unit * kBreathSprint);
  if (now.has_ball) change = int(float(change) - (unit + unit));
  return change;
}

int EnergyChange(const Load& load, float ticks_per_second, int whole_ticks_per_second) {
  const int emptied = load.out_of_the_match ? int(int64_t(ticks_per_second * kEmptiedPerSecond + 0.5f)) : 0;
  const int strain = kOutOfBreath - load.breath_percent / 100 +
                     2 * (load.team_presses + 5 * load.action_37_just_begun + load.action_52 + load.ai_state_17_unset + emptied);
  const int change = kByPace[int(load.pace)] - kStrain * strain - 2 * (load.action_3_on_the_ball + load.ai_state_costs) -
                     3 * load.ai_state_16_unset - !load.side_has_ball;
  return change * kEnergyTicksPerSecond / whole_ticks_per_second;
}

int EnergyLeft(int energy, int change) { return energy + change < kExhausted ? 0 : energy + change; }

int EnergyFromBreak(Break which, int place_kind, float match_length) {
  const bool half_time = which == Break::kHalfTime;
  const int gain = int(match_length * (half_time ? kHalfTime : kExtraTime));
  if (place_kind >= 1 && place_kind <= 2) return gain + int(match_length * (half_time ? kHalfTimeKinds1To2 : kExtraTimeKinds1To2));
  if (place_kind >= 3 && place_kind <= 6) return gain + int(match_length * (half_time ? kHalfTimeKinds3To6 : kExtraTimeKinds3To6));
  return gain;
}

}  // namespace pes::stamina
