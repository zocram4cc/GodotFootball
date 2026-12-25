// The match's clock and the time added on. Nothing here knows PES's memory; pes_adapter.cpp does.
// All times are in units of 1/60 of a second of the match: a half has 162,000.
#pragma once
#include "../match_steps/stoppages.hpp"
#include "numbers.hpp"
#include "periods.hpp"

namespace pes::match_periods {

struct Speed {
  float minutes;           // the setting: so long the whole match lasts for the one who plays it
  float unknown_5C, unknown_60;  // both 1 in every match seen
};
// How far the match's clock runs in a frame.
float UnitsPerFrame(const Speed& speed, float frames_per_second);

bool IsHalf(Period period);
bool IsExtraHalf(Period period);
float LengthOf(Period half);

struct Interruption {
  match_steps::Reason reason;
  restart::Restart restart;
  bool is_placing;       // the one frame at which each stoppage is counted
  bool brings_change;    // a substitution is being carried out: counts in every frame it takes
  bool is_treatment;     // INF
};
// How many frames of the running clock a stoppage adds to the half. Nothing once the half is over or six minutes are reached.
uint16_t FramesAdded(const Interruption& stop, Period period, float clock, float added, uint32_t frames_per_second);
float NoMoreThanTheMost(float added);

// The half may end from here on; only whole minutes of the added time count.
bool IsTimeUp(float clock, float added, bool is_extra_half);

}  // namespace pes::match_periods
