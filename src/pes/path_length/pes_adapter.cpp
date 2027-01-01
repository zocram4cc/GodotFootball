// Between PES's match and length.hpp: 0x140A760E0, (the way, where he stands) -> metres.
#include <bit>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "length.hpp"
#include "numbers.hpp"

namespace {

using namespace pes::path_length;
using pes::At;
using pes::carrier::Vec3;

enum { RCX = 1, RDX = 2 };

void WayLeft(PesState& s) {
  const uint64_t way = s.gpr[RCX];
  const float metres = LengthOfTheWayLeft(At<Vec3>(s.gpr[RDX]), At<uint8_t>(way + kNext), At<uint8_t>(way + kCount),
                                          [way](uint32_t i) -> const Vec3& { return At<Vec3>(way + kPoints + i * kPointBytes); });
  s.xmm[0][0] = std::bit_cast<uint32_t>(metres);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140A760E0, WayLeft)
