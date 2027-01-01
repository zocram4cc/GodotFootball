// Between PES's match and near.hpp: 0x140670B80 (match AI, unused, the man, the point) answers a byte.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "near.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::point_near_play;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kSpot = 0x2482C, kSideDirection = 0x254;

void PointNearPlayReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], ai = s.gpr[RCX], point = s.gpr[R9];
  const int32_t man = int32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  const uint64_t side = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), uint32_t(man >= kTeamSize && man < kPlayers));
  s.gpr[RSP] = entry;
  const uint64_t analysis = At<uint64_t>(ai + 0x18), field = At<uint64_t>(Main() + kMainField);
  const float up = float(At<int8_t>(side + kSideDirection)) * At<float>(analysis + kSpot);
  s.gpr[RAX] = IsNear(up, At<float>(field + 0x18), At<float>(field + 0x10), At<float>(field + 0x14), At<float>(point + 8),
                      At<float>(analysis + kSpot + 8));
}

}  // namespace

PES_REPLACE_ANSWERS(140670B80, PointNearPlayReplaced, 1)
