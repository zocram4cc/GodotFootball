#pragma once

#include <cstdint>

#include "pes/match_frame.hpp"

namespace pes {

// What the statistics do not hold of the two sides' men.
struct ReportTeams {
  const uint8_t* names = nullptr;      // the names PES shows, 40 men a side (0x1414C2170)
  const uint8_t* shirts[2] = {};       // the match's data: a u16 a man
  const uint8_t* squads[2] = {};       // registry::OrderInfo's data: who the man of the match is, by the key each man has there
  const float* area_steps = nullptr;   // the five steps of the play area's greens (0x1425B69E0)
};
// record: registry::EventInfo's statistics (0x140A3E8A0).
void ReadMatchReport(const uint8_t* record, const ReportTeams& teams, MatchReport& out);

}  // namespace pes
