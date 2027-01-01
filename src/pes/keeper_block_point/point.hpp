// 0x14058CF90: where, when and how high a keeper blocks; asked by 0x14058F600.
#pragma once
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::keeper_block_point {

// `frames` gets the frames till the block, `point` where, `to_the_ball` whether he meets the ball itself, `thrown` whether he goes to a spot.
// `asker` is PES's record of the keeper's question. False: no motion of his does it.
bool Find(PesState& s, int32_t& frames, uint64_t asker, carrier::Vec3& point, uint8_t& to_the_ball, uint8_t& to_a_spot);

}  // namespace pes::keeper_block_point
