#pragma once

#include <cstdint>

#include "pes/match_frame.hpp"

namespace pes {

// record: registry::EventInfo's statistics (0x140A3E8A0). names: the names PES shows, 40 men a side (0x1414C2170).
void ReadMatchReport(const uint8_t* record, const uint8_t* names, MatchReport& out);

}  // namespace pes
