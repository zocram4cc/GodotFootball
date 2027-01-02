// 0x14059B630: how surely a man is first at a point, 0 to 1, against one of theirs near him and another. Asked by 0x14059A1F0.
#pragma once
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::point_race {

float Rate(PesState& s, uint64_t teams, int32_t man, uint64_t point);

}  // namespace pes::point_race
