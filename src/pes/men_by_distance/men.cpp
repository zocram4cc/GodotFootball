// UNPROVEN: not built, not compared.
#include "men.hpp"

#include <algorithm>

#include "../carrier_memory.hpp"
#include "../defence_memory.hpp"
#include "../pes_call.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_140A8F860(PesState& s);
void pes_fn_140474C40(PesState& s);

namespace pes::men_by_distance {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kMatchOutOfPlay = 0x175E;  // a byte for each of the 22; a set one leaves the man out (INF: why)

}  // namespace

void Fill(PesState& s, List& list, int32_t side, uint64_t point) {
  const uint64_t match = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainMatch);
  list.count = 0;
  for (int i = 0; i < 11; ++i) {
    const int32_t man = side * 11 + i;
    if (uint32_t(man) > 21) continue;
    if (At<uint8_t>(match + kMatchOnThePitch + man) == 0 || At<uint8_t>(match + kMatchOutOfPlay + man) != 0) continue;
    const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(man));
    float at[4] = {};
    *reinterpret_cast<Vec3*>(at) = At<Vec3>(body + kMotionPosition);
    Entry entry{man, 0, 0, *reinterpret_cast<const Vec3*>(at)};
    entry.distance = pes::CallFromPesFrame<float>(s, pes_fn_140A8F860, point, AddressOf(at));
    float angle[4] = {};
    entry.angle = At<float>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, point, AddressOf(angle), AddressOf(at)));
    list.men[list.count++] = entry;
  }
  // 0x14063C250 with 0x14063CD60: a stable sort by distance.
  if (list.count >= 2)
    std::stable_sort(list.men, list.men + list.count, [](const Entry& a, const Entry& b) { return b.distance > a.distance; });
}

}  // namespace pes::men_by_distance
