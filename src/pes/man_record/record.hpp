// 0x14092D580: a man's record brought up to date from his brain, once a frame. Asked by 0x14092F320. The record's fields are PES's; what most of
// them mean is OPEN, so they are named by their places.
#pragma once
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::man_record {

void Update(PesState& s, uint64_t brain, uint64_t record);

}  // namespace pes::man_record
