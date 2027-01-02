// 0x14063C670: one side's men on the pitch, the nearest to a point first. Asked by 0x142119390.
#pragma once
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::men_by_distance {

struct Entry {
  int32_t man;
  float distance;  // from the point, over the pitch
  float angle;     // of the way from the point to him
  carrier::Vec3 at;
};
struct List {
  uint32_t count;
  Entry men[11];
};
static_assert(sizeof(Entry) == 24 && sizeof(List) == 4 + 11 * 24);

void Fill(PesState& s, List& list, int32_t side, uint64_t point);

}  // namespace pes::men_by_distance
