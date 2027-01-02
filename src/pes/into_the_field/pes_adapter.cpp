// Between PES's match and field.hpp: a place beyond the pitch brought back on to it (0x140A54560).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "field.hpp"

#define PES_FUNCTIONS(X) X(140A90D80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xA8;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kEnd = 0x30, kStart = 0x40, kMet = 0x50;

// (the field, the place, from, the margin up the pitch in xmm3, the margin across on the stack)
void Bring(PesState& s) {
  using pes::into_the_field::Point;
  const uint64_t entry = s.gpr[RSP], field = s.gpr[RCX], place = s.gpr[RDX], from = s.gpr[R8], stack = entry - kFrame;
  const float length = std::bit_cast<float>(uint32_t(s.xmm[3][0])) + At<float>(field);
  const float width = At<float>(entry + 0x28) + At<float>(field + 4);
  s.gpr[RSP] = stack;
  At<Point>(stack + kMet) = {0, 0, 0};
  pes::into_the_field::Bring(At<Point>(place), length, width, [&](const Point& a, const Point& b) {
    At<Point>(stack + kStart) = a;
    At<Point>(stack + kEnd) = b;
    const bool meets = CallFromPesFrame<bool>(s, pes_fn_140A90D80, stack + kMet, from, place, stack + kStart, stack + kEnd);
    if (meets) At<Point>(place) = At<Point>(stack + kMet);
    return meets;
  });
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(140A54560, Bring, {s.gpr[RDX], 12})
