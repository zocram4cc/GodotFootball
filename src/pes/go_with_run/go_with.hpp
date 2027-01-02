// Whether a man should go with another's run (PES's rules; who is who is INF). No address of PES's here. x runs up the pitch, z across it.
#pragma once
#include <cmath>

namespace pes::go_with_run {

// `sign` is the side's +1 or -1 up the pitch. The runner is the man whose run it is, the other the man PES also looks at, and "he" the man asked about.
struct Numbers {
  float sprint_m = 100, sprint_s = 12.9f, jog_s = 22.5f;  // so long PES takes for 100 m
  float running_share = 0.7f;      // of a sprint
  int least_class = 3;             // of a runner who is not running that fast (OPEN what the class is)
  float heading_deg = 75;          // off straight ahead
  float across_short_m = 3;        // central: this far inside the box's half width
  float ahead_of_him_m = 8;        // the runner must be ahead of him by less than this
  float other_deep_m = 5;          // past the box line, when PES's own test of the other passes
  float beyond_line_m = 20;        // the runner may be this far beyond the side's line
  float other_very_deep_m = 10, across_short_of_very_deep_m = 5;  // and central by this much, not by across_short_m
  float quick_share = 0.8f, slower_share = 0.9f;  // of a jog
  int class_of_slow_other = 4;
  int action_that_needs_no_test = 39, action_of_a_slow_other = 1;  // OPEN names
  float close_m = 15;
};
inline constexpr Numbers kPes;

template <class Run>
bool IsOneToGoWith(Run& run, const Numbers& n = kPes) {
  const float speed = run.RunnerSpeed();
  const float sprint = n.sprint_m / (run.TicksASecond() * n.sprint_s);
  run.LookAtTheOthers();
  if (!(speed > sprint * n.running_share) && run.RunnerClass() < n.least_class) return false;
  if (!(n.heading_deg > std::fabs(run.RunnerOffAhead()))) return false;

  const float others_speed = run.OtherSpeed();
  const float jog = n.sprint_m / (run.TicksASecond() * n.jog_s);
  const float sign = run.Sign();
  if (-run.BoxLine() > sign * run.OtherUp() && run.BoxHalfWidth() - n.across_short_m > std::fabs(run.OtherAcross())) return false;

  const int holder = run.WhoOfOursHasTheRunner();  // -1: nobody, or he himself
  const bool his = run.IsTheRunnerHis();
  run.KeepTheRunnersPlace();
  if (holder >= 0 && run.CachedValueOf(holder) == 0) return false;  // OPEN what the value is
  run.TouchHisRecord();

  const float runner_up = sign * run.RunnerUp(), his_up = sign * run.HisUp();
  if (!(runner_up > his_up) || !(his_up + n.ahead_of_him_m > runner_up)) return false;
  if (run.TestOfTheOther() && n.other_deep_m - run.BoxLine() > sign * run.OtherUp()) return false;
  if (!(sign * run.SidesLine() + n.beyond_line_m > runner_up)) return false;
  if (run.BoxHalfWidth() - n.across_short_of_very_deep_m > std::fabs(run.OtherAcross()) && n.other_very_deep_m - run.BoxLine() > sign * run.OtherUp() &&
      run.OtherOffAheadByPes() < n.heading_deg)
    return false;

  if (n.quick_share * jog <= others_speed || run.OtherClass() == n.class_of_slow_other) {
    if (n.heading_deg > std::fabs(run.OtherOffAhead())) {
      if (run.RunnerAction() != n.action_that_needs_no_test && !run.PassesTheRunnerTest()) return false;
      if (!(jog * n.slower_share > others_speed) && run.OtherAction() != n.action_of_a_slow_other) return false;
    }
  }
  return n.close_m * n.close_m > run.RunnerToOtherSquared() || his;
}

}  // namespace pes::go_with_run
