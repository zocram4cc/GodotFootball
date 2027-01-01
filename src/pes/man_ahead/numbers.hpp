// The numbers of "where will this man be" (0x140597FF0); PES's values.
#pragma once

namespace pes::man_ahead {

struct Numbers {
  float kmh_share = 0.6944444f;                                        // over the ticks of a second, handed to PES's speed question
  float seconds_per_hour = 3600.0f;
  float walk_m_h = 5000.0f, jog_m_h = 11000.0f, run_m_h = 16000.0f, sprint_m_h = 28000.0f;
  int ticks_per_step = 2;
  float gather_s = 0.3f, gather_slow_s = 0.15f, round = 0.5f;  // how long he takes from one pace to the next
};

}  // namespace pes::man_ahead
