// 0x140A3A500: is a man on the side of the pitch where the ball is (or, out of play, the spot)? Asked by 0x140A3A690.
#pragma once
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::by_the_ball {

// `half_only`: the same half along the pitch. Otherwise the same quarter, and no more than 14 m apart across it.
// `asker` is PES's record with the man at +4.
bool Is(PesState& s, uint64_t asker, bool half_only);

}  // namespace pes::by_the_ball
