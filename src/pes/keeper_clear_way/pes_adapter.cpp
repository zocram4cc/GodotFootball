// Between PES's match and rank.hpp (0x1421334D0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "rank.hpp"

void pes_fn_141E53540(PesState& s);  // PES's sort: (first, count, size, which goes first)

namespace {

using namespace pes::keeper_clear_way;
using pes::At;

enum { RCX = 1, RDX = 2, R8 = 8, R9 = 9 };
constexpr uint64_t kThoughtWays = 0x40;  // the 32 ways in what he thought

// (what he thought, his team's heading, which way goes first)
void RankTheWays(PesState& s) {
  const uint64_t ways = s.gpr[RCX] + kThoughtWays, goes_first = s.gpr[R8];
  const float heading = s.x_f32(1);
  const Numbers n;
  for (int k = 0; k < n.ways; ++k) At<Way>(ways + k * sizeof(Way)) = WayNumber(k, heading, n);
  s.gpr[RCX] = ways;
  s.gpr[RDX] = uint64_t(n.ways);
  s.gpr[R8] = sizeof(Way);
  s.gpr[R9] = goes_first;
  pes_fn_141E53540(s);  // PES's last act, from its caller's stack
}

}  // namespace

PES_REPLACE(1421334D0, RankTheWays, {s.gpr[RCX] + kThoughtWays, 0x100})
