// The ticks a man needs to run to a place: the way there at the speed he can build up, and what turning towards it costs him.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::ticks_to_run {

// A share of a second in whole ticks, as PES rounds it.
template <typename He>
uint32_t Ticks(He& he, float seconds) {
  return uint32_t(uint64_t(he.TicksPerSecondAsNumber() * seconds + 0.5f));
}

struct Pace {
  float sprint, top, jog, walk;  // metres a tick; `top` is reckoned as `sprint` is, `run` comes between
};

// Running and turning together, two ticks at a time, until the distance is covered.
template <typename He>
uint32_t RunWhileTurning(He& he, float distance, float speed, float off, const Pace& pace, float run_pace, float angle_a_tick, const Numbers& n) {
  uint32_t ticks = 0;
  float covered = 0, turned = 0;
  for (;;) {
    bool turns = off > turned;
    const bool coming_round = !(turned >= off);
    // Still coming round fast enough on a gentle turn, he only goes on turning; else he also gains speed.
    const bool only_turns = coming_round && !(pace.top * n.turn_worth > speed) && !(off > n.sharp_deg);
    if (only_turns) {
      turns = true;
    } else {
      float gain_time = he.TicksPerSecondAsNumber() * n.slow_gain_s, gain;
      if (speed >= run_pace) {
        gain = pace.top - run_pace;
        gain_time = he.TicksPerSecondAsNumber() * n.fast_gain_s;
      } else if (!(speed >= pace.jog)) {
        gain = pace.jog - pace.walk;
        gain_time = he.TicksPerSecondAsNumber() * n.low_gain_s;
      } else {
        gain = run_pace - pace.jog;
      }
      if (speed < pace.sprint) {
        gain /= float(uint32_t(uint64_t(gain_time + 0.5f)));
        speed += gain * 2.0f;
      }
      turns = off > turned;
    }
    if (turns) turned += angle_a_tick * 2.0f;
    covered += speed * 2.0f;
    ticks += 2;
    if (covered >= distance) return ticks;
    if (!(int32_t(ticks) <= int32_t(uint32_t(uint64_t(he.TicksPerSecondAsNumber() * n.longest_s + 0.5f))))) break;
  }
  return uint32_t(int32_t(distance / pace.sprint));
}

// Running straight: up to three steps of speed, then at the speed reached.
template <typename He>
uint32_t RunStraight(He& he, float distance, float speed, float off, const Pace& pace, float run_pace, float angle_a_tick, const Numbers& n) {
  uint32_t ticks = 0;
  float covered = 0;
  if (speed > pace.top * n.turn_worth && n.sharp_deg > off) {
    const float turning = off / angle_a_tick;
    covered = turning * speed;
    if (covered >= distance) return uint32_t(int32_t(distance / speed));
    covered += 0.0f;
    ticks = uint32_t(int32_t(turning));
  }
  const struct {
    float top, floor, seconds;
  } steps[] = {{pace.jog, pace.walk, n.first_step_s}, {run_pace, pace.jog, n.second_step_s}, {pace.top, run_pace, n.third_step_s}};
  for (const auto& step : steps) {
    if (!(step.top > speed)) continue;
    const float range = step.top - step.floor, short_of = step.top - speed;
    const float count = he.TicksPerSecondAsNumber() * step.seconds + n.half;
    const float middle = range * n.middle_percent / n.metres_per_cm + step.floor;
    speed = speed > middle ? speed : middle;
    const float a_tick = range / float(uint32_t(uint64_t(count)));
    const float long_it = short_of / a_tick;
    const float there = speed * long_it + covered;
    if (there >= distance) break;
    ticks += uint32_t(int32_t(long_it));
    covered = there;
    speed = step.top;
  }
  return ticks + uint32_t(int32_t((distance - covered) / speed));
}

template <typename He>
uint32_t TicksToRun(He& he, float distance, bool turning, const Numbers& n = kPes) {
  he.Look();
  const float bearing = he.BearingToThePlace();
  const float behind = std::abs(he.OffHisFacing(bearing));
  const float run = he.HeadingOfHisRun(n.speed_made_of);
  const auto a_tick = [&he, &n](float pace) {
    const float scaled = he.TicksPerSecondAsNumber() * pace;
    return n.metres_per_cm / scaled;
  };
  const float sprint = a_tick(n.sprint_pace);
  const float top = a_tick(n.sprint_pace);
  const float run_pace = a_tick(n.run_pace_of);
  const float jog = a_tick(n.jog_pace);
  const float walk = a_tick(n.walk_pace);
  const Pace pace{sprint, top, jog, walk};
  const float speed = he.Speed(n.speed_made_of);
  const float rate = he.TicksPerSecondAsNumber();
  const float kmh = rate * n.seconds_in_a_minute * n.seconds_in_a_minute / n.metres_in_a_km * speed;
  // The ramps here and below are written so that a value that is not a number goes through them, as in PES.
  const float moving = n.moving_from_kmh >= kmh ? 0 : !(kmh >= n.moving_to_kmh) ? (kmh - n.moving_from_kmh) / n.moving_span_kmh : 1.0f;
  const float least = (1.0f - moving) * n.keeps_wide_deg + n.keeps_least_deg, most = least + n.keeps_fade_deg;
  const float off = std::abs(he.Apart(run, bearing));
  const float keeps = least >= off ? 1.0f : !(off >= most) ? (off - most) / (least - most) : 0;
  const float start = he.UnknownOfAnAngle(off + 90) * speed * keeps;  // 0x140A92C80: his speed along the way
  const float angle_a_tick = float(Ticks(he, 1)) * n.angle_per_s / n.angle_per;

  const uint32_t ticks = turning ? RunWhileTurning(he, distance, start, off, pace, run_pace, angle_a_tick, n)
                                 : RunStraight(he, distance, start, off, pace, run_pace, angle_a_tick, n);

  const float u = n.behind_from_deg >= behind ? 0 : !(behind >= n.behind_to_deg) ? (behind - n.behind_from_deg) / n.behind_span_deg : 1.0f;
  const uint32_t turn_round = uint32_t(int32_t(float(Ticks(he, n.turning_s)) * u));
  const float off_run = std::abs(he.Apart(he.HeadingOfHisRun(n.speed_made_of), bearing));
  const float q = n.off_run_from_deg >= off_run ? 0
                  : !(off_run >= n.off_run_to_deg) ? (off_run - n.off_run_from_deg) / n.off_run_span_deg
                                                   : 1.0f;
  uint32_t off_cost = uint32_t(int32_t(float(Ticks(he, n.off_run_s)) * moving));
  if (he.MotionByte() == n.slower_motion) off_cost = uint32_t(int32_t(float(int32_t(off_cost)) * n.half));
  return uint32_t(int32_t(float(int32_t(off_cost)) * q + float(int32_t(turn_round)))) + ticks;
}

}  // namespace pes::ticks_to_run
