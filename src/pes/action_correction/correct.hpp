// 0x1409F5260: the chosen action put right for a state of the match. Asked by the choice (0x14092C9F0).
#pragma once
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::action_correction {

// Returns the action to take; 0 when the match has no record of its events.
uint32_t Correct(PesState& s, uint32_t action, uint64_t asker);

}  // namespace pes::action_correction
