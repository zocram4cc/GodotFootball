// Between PES's match and rules.hpp: 0x14060A0B0, 0x140611BD0, 0x14061E7C0, 0x14062AEC0, 0x14062FE00.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A714A0) X(14062EDC0) X(141E5D4C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;
using namespace pes::small_asks;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// 0x14060A0B0: (object, man) -> his bit of the mask at +0x24, while the byte at +0x18 is set
void Marked(PesState& s) {
  const uint64_t object = s.gpr[RCX];
  s.gpr[RAX] = At<uint8_t>(object + 0x18) && InMask(At<int32_t>(object + 0x24), uint32_t(s.gpr[RDX]));
}

// 0x140611BD0: (unused, man) -> in state 2 or 3 of one kind with 2 at +0x40
void Further(PesState& s) {
  constexpr uint64_t kBelow = 0x28;  // one register and 0x20 bytes
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const auto Record = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), man); };
  const bool yes = LooksFurther(At<int8_t>(Record() + 1)) && At<uint8_t>(Record() + 0x40) == 2;
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = yes;
}

// 0x14061E7C0: (analysis, side's byte, man) -> his figure in 0x140A714A0's list
void Listed(PesState& s) {
  constexpr uint64_t kBelow = 0x28;
  const uint64_t first = s.gpr[RCX], second = s.gpr[RDX];
  const int32_t man = int32_t(uint32_t(s.gpr[R8]));
  s.gpr[RSP] -= kBelow;
  const uint64_t list = CallFromPesFrame<uint64_t>(s, pes_fn_140A714A0, first, second);
  s.gpr[RSP] += kBelow;
  float figure = 0.0f;
  if (uint32_t(man) < uint32_t(kNumbers.players)) figure = At<float>(list + Row(At<uint8_t>(list + man + 0xB2), man) * 8 + 4);
  s.set_x_f32(0, figure);
}

// 0x14062AEC0: (object, man) -> the byte at +0xD of his record among 24
void Flagged(PesState& s) {
  const uint64_t object = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  bool set = false;
  if (man < uint32_t(kNumbers.players))
    for (int k = 0; k < kNumbers.records; ++k)
      if (At<uint32_t>(object + k * 116 + 0x20) == man) {
        set = At<uint8_t>(object + k * 116 + 0xD) != 0;
        break;
      }
  s.gpr[RAX] = set;
}

// 0x14062FE00: (object) -> 0x14062EDC0's figure, scaled and shifted by setting 187
void Scaled(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // one register and 0x30 bytes
  const uint64_t object = s.gpr[RCX], second = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  float figure = CallFromPesFrame<float>(s, pes_fn_14062EDC0, object, second);
  const uint64_t settings = CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, At<uint64_t>(object + 8), 187u);
  s.gpr[RSP] += kBelow;
  figure *= At<float>(settings + 0x58);
  figure += At<float>(settings + 0x68);
  s.set_x_f32(0, figure);
}

}  // namespace

PES_REPLACE_ANSWERS(14060A0B0, Marked, 1)
PES_REPLACE_ANSWERS(140611BD0, Further, 1)
PES_REPLACE_ANSWERS_A_FLOAT(14061E7C0, Listed)
PES_REPLACE_ANSWERS(14062AEC0, Flagged, 1)
PES_REPLACE_ANSWERS_A_FLOAT(14062FE00, Scaled)
