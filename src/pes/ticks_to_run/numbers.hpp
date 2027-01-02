// Every number of how long a man needs to run a distance (PES's 0x140654E60). Values are PES2021.exe's.
#pragma once

namespace pes::ticks_to_run {

struct Numbers {
  float speed_made_of = 0.694444418f;  // metres a second, divided by the ticks of one: the speed asked of 0x140A6C6D0
  float metres_per_cm = 100;          // speeds below are kept as metres a tick, made from these with 100 / (ticks a second * number)
  float sprint_pace = 12.9f, run_pace_of = 22.5f, jog_pace = 32.7f, walk_pace = 72;
  // How fast he already is, km/h: from here he pays for turning, in full from there.
  float moving_from_kmh = 11, moving_to_kmh = 22, moving_span_kmh = 11;
  float seconds_in_a_minute = 60, metres_in_a_km = 1000;
  float keeps_wide_deg = 35, keeps_least_deg = 30, keeps_fade_deg = 25;  // how far off the way his speed still serves him
  // A man who has to turn while he runs.
  float turn_worth = 0.8f, sharp_deg = 55, slow_gain_s = 0.3f, fast_gain_s = 1.3f, low_gain_s = 0.15f, longest_s = 20;
  float angle_per_s = 2, angle_per = 48;
  // The three steps up to full speed: how long each takes, seconds.
  float first_step_s = 0.15f, second_step_s = 0.3f, third_step_s = 1.3f, middle_percent = 50;
  // Turning at the start.
  float behind_from_deg = 90, behind_to_deg = 155, behind_span_deg = 65, turning_s = 0.25f;
  float off_run_from_deg = 65, off_run_to_deg = 120, off_run_span_deg = 55, off_run_s = 0.4f;
  int slower_motion = 3;  // in this motion that costs half
  float half = 0.5f;
};

inline constexpr Numbers kPes{};

}  // namespace pes::ticks_to_run
