// Between PES's match and memory.hpp: pieces of the goalkeeper's memory (0x140581B00).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "memory.hpp"

#define PES_FUNCTIONS(X) X(140581A40) X(14058F0F0) X(140587A60) X(140587F40) X(140A71440)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
namespace km = pes::keeper_memory;

constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's: what they call runs there
constexpr uint64_t kMemoryPart = 0x0C, kMemoryBytes = 0x150, kMemoryLast = 0x13C, kMemoryTwo = 0x149;
constexpr uint64_t kMatchFrame = 0x1198;

// (the memory) -> the memory: emptied
void Empty(PesState& s) {
  const uint64_t entry = s.gpr[RSP], memory = s.gpr[RCX];
  s.gpr[RSP] = entry - kFrame;
  CallFromPesFrame(s, pes_fn_140581A40, memory + kMemoryPart);
  std::memset(reinterpret_cast<void*>(memory), 0, kMemoryBytes);
  CallFromPesFrame(s, pes_fn_14058F0F0, memory + kMemoryPart);
  At<uint8_t>(memory + kMemoryTwo) = 2;
  At<uint64_t>(memory + kMemoryLast) = 0;
  At<int32_t>(memory + kMemoryLast + 8) = 0;
  s.gpr[RSP] = entry;
  s.gpr[RAX] = memory;
}

// (the angle*, the result*, the factor in xmm2) -> the result*: the angle in a circle, times the factor, in a circle
void Scale(PesState& s) {
  const float factor = std::bit_cast<float>(uint32_t(s.xmm[2][0]));
  const uint64_t out = s.gpr[RDX];
  At<float>(out) = km::InACircle(factor * km::InACircle(At<float>(s.gpr[RCX])));
  s.gpr[RAX] = out;
}

void Cached(PesState& s, uint64_t kept_frame, void (*work)(PesState&)) {
  const uint64_t entry = s.gpr[RSP], ticks = s.gpr[RCX], memory = s.gpr[RDX], third = s.gpr[R8];
  const int now = At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame);
  s.gpr[RSP] = entry - kFrame;
  const bool answer = km::OnceAFrame(At<int>(ticks), now, At<int>(memory + kept_frame), At<int>(memory + kept_frame + 4), At<uint8_t>(memory + kept_frame + 8),
                                     [&] { return CallFromPesFrame<uint8_t>(s, work, ticks, third); });
  s.gpr[RSP] = entry;
  s.gpr[RAX] = answer ? At<uint8_t>(memory + kept_frame + 8) : 0;
}

// (the ticks*, the memory, who) -> whether; the two kept answers
void KeptA(PesState& s) { Cached(s, 0x1380, pes_fn_140587A60); }
void KeptB(PesState& s) { Cached(s, 0x1374, pes_fn_140587F40); }

// (what 0x140A71440 takes, .., the entry) -> its angle turned half round, in xmm0
void Opposite(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const int64_t which = int32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  const uint64_t list = CallFromPesFrame<uint64_t>(s, pes_fn_140A71440, s.gpr[RCX], s.gpr[RDX]);
  const float angle = km::InACircle(At<float>(list + which * 4) + 180.0f);
  s.gpr[RSP] = entry;
  s.xmm[0][0] = std::bit_cast<uint32_t>(angle), s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS(140581B00, Empty, 8, {s.gpr[RCX], 0x150})
PES_REPLACE_ANSWERS(140581CE0, Scale, 8, {s.gpr[RDX], 4})
PES_REPLACE_ANSWERS(1405879E0, KeptA, 1, {s.gpr[RCX], 4}, {s.gpr[RDX] + 0x1380, 9})
PES_REPLACE_ANSWERS(140587EC0, KeptB, 1, {s.gpr[RCX], 4}, {s.gpr[RDX] + 0x1374, 9})
PES_REPLACE_ANSWERS_A_FLOAT(140587E20, Opposite)
