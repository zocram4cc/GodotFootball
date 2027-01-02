// The order of the sums is PES's (0x14084BBD0, 0x140855230, 0x140855D70, 0x140862370, 0x140798390): another one rounds differently.
#include "target.hpp"

#include <algorithm>

namespace pes::trap_target {
namespace {

// In this order for PES's compares: a NaN length is the least and then stays within the most.
float Stretched(float length, const Stretch& by) { return std::min(by.max, std::max(by.min, length * by.ratio)); }

float BySpeed(const Trap& trap, const Tuning& t) {
  float ahead = t.by_speed_ahead;
  if (trap.after == Gait::kRuns && trap.dash_is_ordered) ahead += t.by_speed_dash;
  return trap.burst_is_ordered ? t.by_speed_burst + ahead : ahead;
}

// By how he moves before the touch and after it.
float ByTheRule(const Trap& trap, const Tuning& t, const Numbers& n) {
  if (t.by_speed) return BySpeed(trap, t);
  if (trap.before == Gait::kOther || trap.after == Gait::kOther) return 0;
  float ahead = t.ahead[int(trap.before)][int(trap.after)];
  if (trap.after == Gait::kStands) return trap.dash_is_ordered ? ahead + n.farther_to_dash_after_a_stop : ahead;
  if (trap.after == Gait::kRuns && trap.dash_is_ordered) {
    ahead = Stretched(ahead, t.dash);
    if (trap.before == Gait::kStands && trap.is_of_band_1) ahead += n.farther_from_a_stand;
  }
  return trap.burst_is_ordered ? Stretched(ahead, t.burst) : ahead;
}

bool IsFor(const Farther& entry, const Trap& trap) {
  if (std::ranges::find(entry.motions, trap.motion) == entry.motions.end()) return false;
  return entry.when == Only::kAlways || (entry.when == Only::kInCase14) == trap.is_case_14;
}

}  // namespace

float Ahead(const Trap& trap, const Tuning& tuning, const Numbers& n) {
  for (const Farther& entry : kAlwaysAsFar)
    if (IsFor(entry, trap)) return entry.metres;
  for (const Farther& entry : kFarther)
    if (IsFor(entry, trap)) return ByTheRule(trap, tuning, n) + entry.metres;
  if (trap.motion == kNeverForADash) {
    Trap without_dash = trap;
    without_dash.dash_is_ordered = false;
    return ByTheRule(without_dash, tuning, n);
  }
  if (!trap.kick_waits) return ByTheRule(trap, tuning, n);
  return trap.after == Gait::kOther ? 0 : tuning.ahead_for_a_kick[int(trap.after)];
}

float TicksToTarget(const Playing& motion, int32_t after_60ths, float ticks_per_second) {
  const float to_its_end = motion.speed == 0 ? 0 : float(motion.length - motion.played) / motion.speed;
  return ticks_per_second * float(after_60ths) / 60 + to_its_end;
}

bool BindsHimToItsEnd(int motion, int released_from) { return motion == kNeverLeftEarly || released_from < 1; }

int FreeFrom(const Release& release, const Binding& binding, float ticks_per_second) {
  const auto ticks = [&](int32_t sixtieths) { return int(ticks_per_second * float(sixtieths) / 60 + 0.5f); };
  if (!release.last_touch) return release.from;

  const int free = std::max(release.from, *release.last_touch + 1), limit = ticks(binding.limit_60ths) + *release.last_touch;
  if (free >= limit) return free;
  const int at_most = ticks(binding.at_most_60ths);
  return std::min(free + (at_most - int(binding.control * float(at_most))), limit);
}

}  // namespace pes::trap_target
